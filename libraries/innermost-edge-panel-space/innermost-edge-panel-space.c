#include "innermost-edge-panel-space.h"

#include <gdk/wayland/gdkwayland.h>

/* The spacer must have a size to be shown, and sits under the panel. */
enum {
    SPACER_THICKNESS = 1,
};

struct innermost_edge_panel_space {
    GtkWindow        *panel_window;
    GtkWindow        *spacer_window;
    GdkSurface       *panel_surface; // NULL until the panel is shown
    GtkLayerShellEdge layer_shell_edge;
    const char       *followed_size_property; // the panel's "height" for top and bottom, else "width"
    int               reserved_thickness;
};

struct edge_description {
    enum layer_shell_window_edges edge;
    GtkLayerShellEdge             layer_shell_edge;
    unsigned int                  spacer_anchored_edges;
    const char                   *followed_size_property;
};

static const unsigned int horizontal_sides = LAYER_SHELL_WINDOW_EDGE_LEFT | LAYER_SHELL_WINDOW_EDGE_RIGHT;
static const unsigned int vertical_sides   = LAYER_SHELL_WINDOW_EDGE_TOP | LAYER_SHELL_WINDOW_EDGE_BOTTOM;

static const struct edge_description edge_table[] = {
    {LAYER_SHELL_WINDOW_EDGE_TOP,    GTK_LAYER_SHELL_EDGE_TOP,    LAYER_SHELL_WINDOW_EDGE_TOP | horizontal_sides,    "height"},
    {LAYER_SHELL_WINDOW_EDGE_BOTTOM, GTK_LAYER_SHELL_EDGE_BOTTOM, LAYER_SHELL_WINDOW_EDGE_BOTTOM | horizontal_sides, "height"},
    {LAYER_SHELL_WINDOW_EDGE_LEFT,   GTK_LAYER_SHELL_EDGE_LEFT,   LAYER_SHELL_WINDOW_EDGE_LEFT | vertical_sides,     "width" },
    {LAYER_SHELL_WINDOW_EDGE_RIGHT,  GTK_LAYER_SHELL_EDGE_RIGHT,  LAYER_SHELL_WINDOW_EDGE_RIGHT | vertical_sides,    "width" },
};

static const struct edge_description *
describe_edge(
    enum layer_shell_window_edges edge
)
{
    for (size_t i = 0; i < G_N_ELEMENTS(edge_table); i++) {
        if (edge_table[i].edge == edge) {
            return &edge_table[i];
        }
    }

    return &edge_table[0]; // only single edges are meaningful; top is the common case
}

/*
 * GTK commits layer-shell changes with its next frame, but the compositor
 * never asks a hidden surface for one, and the spacer is always hidden: under
 * the panel and the wallpaper. Committing without a new picture is allowed.
 */
static void
commit_spacer_surface(
    struct innermost_edge_panel_space *space
)
{
    GdkSurface *spacer_surface = gtk_native_get_surface(GTK_NATIVE(space->spacer_window));

    if (spacer_surface == NULL) {
        return; // not shown yet: GTK commits the zone with its first picture
    }

    wl_surface_commit(gdk_wayland_surface_get_wl_surface(spacer_surface));
}

static void
reserve_thickness(
    struct innermost_edge_panel_space *space,
    int                                thickness
)
{
    if (thickness == space->reserved_thickness) {
        return; // most size notifications repeat the size
    }

    space->reserved_thickness = thickness;

    gtk_layer_set_exclusive_zone(space->spacer_window, thickness);
    gtk_layer_set_margin(space->panel_window, space->layer_shell_edge, -thickness);

    commit_spacer_surface(space);
}

static int
read_panel_thickness(
    struct innermost_edge_panel_space *space
)
{
    int thickness = 0;

    g_object_get(space->panel_surface, space->followed_size_property, &thickness, NULL);

    return thickness;
}

static void
handle_panel_resized(
    GObject    *panel_surface,
    GParamSpec *changed_property,
    void       *user_data
)
{
    struct innermost_edge_panel_space *space = user_data;

    if (!gtk_widget_get_mapped(GTK_WIDGET(space->panel_window))) {
        return; // a hidden panel keeps taking no space
    }

    reserve_thickness(space, read_panel_thickness(space));
}

static void
forget_panel_surface(
    struct innermost_edge_panel_space *space
)
{
    if (space->panel_surface == NULL) {
        return;
    }

    g_signal_handlers_disconnect_by_data(space->panel_surface, space);
    g_clear_object(&space->panel_surface);
}

/* The surface, and so the panel's real size, exists from the panel's realization on; GTK may realize it again. Space is taken once it shows. */
static void
handle_panel_realized(
    GtkWidget *panel_window,
    void      *user_data
)
{
    struct innermost_edge_panel_space *space = user_data;

    g_autofree char *notify_signal = g_strconcat("notify::", space->followed_size_property, NULL);

    forget_panel_surface(space);

    space->panel_surface = g_object_ref(gtk_native_get_surface(GTK_NATIVE(panel_window)));

    g_signal_connect(space->panel_surface, notify_signal, G_CALLBACK(handle_panel_resized), space);
}

static GtkWindow *
create_spacer_window(
    GtkApplication                *application,
    GdkMonitor                    *monitor,
    const struct edge_description *edge
)
{
    const struct layer_shell_window_options spacer_options = {
        .surface_namespace = "innermost-edge-panel-space",
        .layer             = GTK_LAYER_SHELL_LAYER_BACKGROUND,
        .monitor           = monitor,
        .anchored_edges    = edge->spacer_anchored_edges,
        .space_reservation = LAYER_SHELL_WINDOW_RESERVE_NO_SPACE,
        .keyboard_mode     = GTK_LAYER_SHELL_KEYBOARD_MODE_NONE,
    };

    GtkWindow *spacer_window = layer_shell_window_create(application, &spacer_options);

    gtk_window_set_default_size(spacer_window, SPACER_THICKNESS, SPACER_THICKNESS);
    gtk_window_present(spacer_window);

    return spacer_window;
}

/* A hidden panel takes no space; shown again, it takes its size. */
static void
handle_panel_hidden(
    GtkWidget *panel_window,
    void      *user_data
)
{
    reserve_thickness(user_data, 0);
}

static void
handle_panel_shown(
    GtkWidget *panel_window,
    void      *user_data
)
{
    struct innermost_edge_panel_space *space = user_data;

    reserve_thickness(space, read_panel_thickness(space));
}

struct innermost_edge_panel_space *
innermost_edge_panel_space_create(
    GtkApplication               *application,
    GtkWindow                    *panel_window,
    GdkMonitor                   *monitor,
    enum layer_shell_window_edges edge
)
{
    const struct edge_description     *description = describe_edge(edge);
    struct innermost_edge_panel_space *space       = g_new0(struct innermost_edge_panel_space, 1);

    *space = (struct innermost_edge_panel_space){
        .panel_window           = panel_window,
        .spacer_window          = create_spacer_window(application, monitor, description),
        .layer_shell_edge       = description->layer_shell_edge,
        .followed_size_property = description->followed_size_property,
    };

    g_signal_connect(panel_window, "realize", G_CALLBACK(handle_panel_realized), space);
    g_signal_connect(panel_window, "map", G_CALLBACK(handle_panel_shown), space);
    g_signal_connect(panel_window, "unmap", G_CALLBACK(handle_panel_hidden), space);

    return space;
}

void
innermost_edge_panel_space_destroy(
    struct innermost_edge_panel_space *space
)
{
    if (space == NULL) {
        return;
    }

    g_signal_handlers_disconnect_by_data(space->panel_window, space);
    forget_panel_surface(space);

    gtk_window_destroy(space->spacer_window);
    g_free(space);
}
