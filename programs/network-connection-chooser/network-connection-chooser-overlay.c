#include <stdbool.h>

#include "bar-anchored-panel-placement.h"
#include "layer-shell-window.h"
#include "network-connection-chooser-overlay.h"
#include "per-monitor-objects.h"

/* How long to wait for the pointer's position before opening on the focused monitor. */
static const guint pointer_wait_milliseconds = 400;

/* Space between the bar and the panel, and between the panel and the monitor's edge. */
static const int panel_gap = 4;

struct overlay_surface {
    struct network_connection_chooser_overlay *overlay;
    GtkWindow                                 *window;
    GdkMonitor                                *monitor;
};

struct network_connection_chooser_overlay {
    GtkApplication             *application;
    GtkWidget                  *panel;
    int                         panel_width;
    struct per_monitor_objects *surfaces;
    struct overlay_surface     *panel_surface; // NULL until the panel is placed
    guint                       pointer_wait_source;
    guint                       dismissal_source;
    bool                        has_seen_monitors;

    const struct network_connection_chooser_overlay_handler *handler;
    void                                                    *user_data;
};

/* ---- dismissal */

static gboolean
report_dismissal(
    void *user_data
)
{
    struct network_connection_chooser_overlay *overlay = user_data;

    overlay->dismissal_source = 0;

    overlay->handler->handle_dismissed(overlay->user_data);

    return G_SOURCE_REMOVE;
}

/* Never from inside an event handler of a surface that the dismissal destroys. */
static void
dismiss(
    struct network_connection_chooser_overlay *overlay
)
{
    if (overlay->dismissal_source == 0) {
        overlay->dismissal_source = g_idle_add(report_dismissal, overlay);
    }
}

/* ---- placement */

static struct bar_anchored_panel_area
measure_area(
    struct network_connection_chooser_overlay *overlay,
    GdkMonitor                                *monitor
)
{
    struct bar_anchored_panel_area area = {0};
    GdkRectangle                   geometry;

    gdk_monitor_get_geometry(monitor, &geometry);
    overlay->handler->find_reserved_space(
        overlay->user_data,
        gdk_monitor_get_connector(monitor),
        &area.space_reserved_above,
        &area.space_reserved_below
    );

    area.monitor_width  = geometry.width;
    area.monitor_height = geometry.height;

    return area;
}

static void
apply_placement(
    GtkWidget                                 *panel,
    const struct bar_anchored_panel_placement *placement
)
{
    gtk_widget_set_halign(panel, GTK_ALIGN_START);
    gtk_widget_set_margin_start(panel, placement->horizontal_margin);
    gtk_widget_set_valign(panel, placement->opens_downward ? GTK_ALIGN_START : GTK_ALIGN_END);
    gtk_widget_set_margin_top(panel, placement->opens_downward ? placement->vertical_margin : 0);
    gtk_widget_set_margin_bottom(panel, placement->opens_downward ? 0 : placement->vertical_margin);
}

static struct bar_anchored_panel_placement
place_next_to_bar(
    struct overlay_surface *surface,
    int                     pointer_x,
    int                     pointer_y
)
{
    struct network_connection_chooser_overlay *overlay = surface->overlay;
    struct bar_anchored_panel_area             area    = measure_area(overlay, surface->monitor);

    return bar_anchored_panel_place(&area, pointer_x, pointer_y, overlay->panel_width, panel_gap);
}

static void
show_panel_with_keyboard(
    struct overlay_surface *surface
)
{
    gtk_window_set_child(surface->window, surface->overlay->panel);
    gtk_layer_set_keyboard_mode(surface->window, GTK_LAYER_SHELL_KEYBOARD_MODE_EXCLUSIVE);
}

/*
 * The surface asks for the keyboard only on demand until the panel is
 * placed: sway does not tell a surface that holds the keyboard exclusively
 * where the pointer is. Afterwards it takes the keyboard, for typing
 * passwords and for Escape.
 */
static void
place_panel_on(
    struct overlay_surface *surface,
    int                     pointer_x,
    int                     pointer_y
)
{
    struct network_connection_chooser_overlay *overlay   = surface->overlay;
    struct bar_anchored_panel_placement        placement = place_next_to_bar(surface, pointer_x, pointer_y);

    overlay->panel_surface = surface;

    g_clear_handle_id(&overlay->pointer_wait_source, g_source_remove);
    apply_placement(overlay->panel, &placement);
    show_panel_with_keyboard(surface);
    overlay->handler->handle_panel_shown(overlay->user_data);
}

static void
place_panel_once(
    struct overlay_surface *surface,
    int                     pointer_x,
    int                     pointer_y
)
{
    if (surface->overlay->panel_surface != NULL) {
        return;
    }

    place_panel_on(surface, pointer_x, pointer_y);
}

static struct overlay_surface *
find_surface_by_connector(
    struct network_connection_chooser_overlay *overlay,
    const char                                *connector_name
)
{
    guint count = per_monitor_objects_count(overlay->surfaces);

    for (guint i = 0; i < count; i++) {
        struct overlay_surface *surface = per_monitor_objects_get_object(overlay->surfaces, i);

        if (g_strcmp0(gdk_monitor_get_connector(surface->monitor), connector_name) == 0) {
            return surface;
        }
    }

    return count > 0 ? per_monitor_objects_get_object(overlay->surfaces, 0) : NULL;
}

/* At the top right of the focused monitor, where the network block of a top bar usually is. */
static gboolean
place_panel_without_pointer(
    void *user_data
)
{
    struct network_connection_chooser_overlay *overlay        = user_data;
    const char                                *connector_name = overlay->handler->find_focused_connector(overlay->user_data);
    struct overlay_surface                    *surface        = find_surface_by_connector(overlay, connector_name);

    overlay->pointer_wait_source = 0;

    if (surface != NULL) {
        place_panel_once(surface, G_MAXINT / 2, 0);
    }

    return G_SOURCE_REMOVE;
}

/* ---- input on a surface */

static void
handle_pointer_entered(
    GtkEventControllerMotion *motion_controller,
    double                    x,
    double                    y,
    void                     *user_data
)
{
    place_panel_once(user_data, (int)x, (int)y);
}

static bool
contains_window_point(
    GtkWidget *window,
    GtkWidget *panel,
    double     x,
    double     y
)
{
    const graphene_point_t window_point = GRAPHENE_POINT_INIT((float)x, (float)y);
    graphene_point_t       panel_point;

    if (!gtk_widget_compute_point(window, panel, &window_point, &panel_point)) {
        return false;
    }

    return gtk_widget_contains(panel, panel_point.x, panel_point.y);
}

static bool
is_inside_panel(
    struct overlay_surface *surface,
    double                  x,
    double                  y
)
{
    if (surface != surface->overlay->panel_surface) {
        return false;
    }

    return contains_window_point(GTK_WIDGET(surface->window), surface->overlay->panel, x, y);
}

/* A click outside the panel, on any monitor, the bar included, closes it. */
static void
handle_click(
    GtkGestureClick *click_gesture,
    int              press_count,
    double           x,
    double           y,
    void            *user_data
)
{
    struct overlay_surface *surface = user_data;

    if (!is_inside_panel(surface, x, y)) {
        dismiss(surface->overlay);
    }
}

static gboolean
handle_key_pressed(
    GtkEventControllerKey *key_controller,
    guint                  key_value,
    guint                  key_code,
    GdkModifierType        modifiers,
    void                  *user_data
)
{
    struct overlay_surface *surface = user_data;

    if (key_value != GDK_KEY_Escape) {
        return FALSE;
    }

    dismiss(surface->overlay);

    return TRUE;
}

static void
listen_for_pointer(
    struct overlay_surface *surface
)
{
    GtkEventController *motion_controller = gtk_event_controller_motion_new();

    g_signal_connect(motion_controller, "enter", G_CALLBACK(handle_pointer_entered), surface);
    gtk_widget_add_controller(GTK_WIDGET(surface->window), motion_controller);
}

/* Button 0 lets the gesture report every mouse button; the capture phase sees clicks before the panel does. */
static void
listen_for_clicks(
    struct overlay_surface *surface
)
{
    GtkGesture *click_gesture = gtk_gesture_click_new();

    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(click_gesture), 0);
    gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(click_gesture), GTK_PHASE_CAPTURE);
    g_signal_connect(click_gesture, "pressed", G_CALLBACK(handle_click), surface);
    gtk_widget_add_controller(GTK_WIDGET(surface->window), GTK_EVENT_CONTROLLER(click_gesture));
}

static void
listen_for_escape(
    struct overlay_surface *surface
)
{
    GtkEventController *key_controller = gtk_event_controller_key_new();

    g_signal_connect(key_controller, "key-pressed", G_CALLBACK(handle_key_pressed), surface);
    gtk_widget_add_controller(GTK_WIDGET(surface->window), key_controller);
}

static void
listen_for_input(
    struct overlay_surface *surface
)
{
    listen_for_pointer(surface);
    listen_for_clicks(surface);
    listen_for_escape(surface);
}

/* ---- surfaces, one per monitor */

static GtkWindow *
create_surface_window(
    GtkApplication *application,
    GdkMonitor     *monitor
)
{
    const struct layer_shell_window_options options = {
        .surface_namespace = "desktop-shell-network-connection-chooser",
        .layer             = GTK_LAYER_SHELL_LAYER_OVERLAY,
        .monitor           = monitor,
        .anchored_edges    = LAYER_SHELL_WINDOW_ALL_EDGES,
        .space_reservation = LAYER_SHELL_WINDOW_IGNORE_OTHER_RESERVATIONS,
        .keyboard_mode     = GTK_LAYER_SHELL_KEYBOARD_MODE_ON_DEMAND, // see place_panel_on
    };

    GtkWindow *window = layer_shell_window_create(application, &options);

    gtk_widget_add_css_class(GTK_WIDGET(window), "desktop-shell-component");
    gtk_widget_add_css_class(GTK_WIDGET(window), "network-connection-chooser-overlay");

    return window;
}

static void *
create_surface(
    void       *user_data,
    GdkMonitor *monitor
)
{
    struct network_connection_chooser_overlay *overlay = user_data;
    struct overlay_surface                    *surface = g_new0(struct overlay_surface, 1);

    *surface = (struct overlay_surface){
        .overlay = overlay,
        .window  = create_surface_window(overlay->application, monitor),
        .monitor = g_object_ref(monitor),
    };

    listen_for_input(surface);
    gtk_window_present(surface->window);

    return surface;
}

/* The panel belongs to the chooser and outlives the surface that showed it. */
static void
destroy_surface(
    void *user_data,
    void *object
)
{
    struct overlay_surface *surface = object;

    if (surface == surface->overlay->panel_surface) {
        gtk_window_set_child(surface->window, NULL);
    }

    gtk_window_destroy(surface->window);
    g_object_unref(surface->monitor);
    g_free(surface);
}

/* A monitor coming or going while the panel is open moves everything: the panel closes. */
static void
handle_monitors_changed(
    void                       *user_data,
    struct per_monitor_objects *surfaces
)
{
    struct network_connection_chooser_overlay *overlay = user_data;

    if (overlay->has_seen_monitors) {
        dismiss(overlay);
    }

    overlay->has_seen_monitors = true;
}

static const struct per_monitor_objects_handler surfaces_handler = {
    .create_object_for_monitor = create_surface,
    .destroy_object            = destroy_surface,
    .handle_monitors_changed   = handle_monitors_changed,
};

struct network_connection_chooser_overlay *
network_connection_chooser_overlay_show(
    GtkApplication                                          *application,
    GtkWidget                                               *panel,
    int                                                      panel_width,
    const struct network_connection_chooser_overlay_handler *handler,
    void                                                    *user_data
)
{
    struct network_connection_chooser_overlay *overlay = g_new0(struct network_connection_chooser_overlay, 1);

    *overlay = (struct network_connection_chooser_overlay){
        .application = application,
        .panel       = g_object_ref(panel),
        .panel_width = panel_width,
        .handler     = handler,
        .user_data   = user_data,
    };

    overlay->surfaces            = per_monitor_objects_create(gdk_display_get_default(), &surfaces_handler, overlay);
    overlay->pointer_wait_source = g_timeout_add(pointer_wait_milliseconds, place_panel_without_pointer, overlay);

    return overlay;
}

void
network_connection_chooser_overlay_destroy(
    struct network_connection_chooser_overlay *overlay
)
{
    if (overlay == NULL) {
        return;
    }

    g_clear_handle_id(&overlay->pointer_wait_source, g_source_remove);
    g_clear_handle_id(&overlay->dismissal_source, g_source_remove);
    per_monitor_objects_destroy(overlay->surfaces);
    g_object_unref(overlay->panel);
    g_free(overlay);
}
