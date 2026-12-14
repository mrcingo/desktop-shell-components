#include "bar/panel.h"
#include "edge-space.h"
#include "layer.h"
#include "label.h"
#include "bar/fullscreen.h"
#include "bar/tabs.h"

static const char container_id_data_key[] = "bar-container-id";

enum {
    MINIMUM_TAB_LABEL_CHARACTERS = 4,
    MAXIMUM_TAB_LABEL_CHARACTERS = 24,
};

struct workspace_window_bar_panel {
    const struct workspace_window_bar_panel_handler *handler;
    void                                            *user_data;
    const struct workspace_window_bar_settings      *settings;
    GdkMonitor                                      *monitor;
    GtkWindow                                       *window;
    struct innermost_edge_panel_space               *space;            // keeps the bar inside sway's bar on the same edge
    struct workspace_window_bar_fullscreen_strip    *fullscreen_strip; // NULL when turned off
    GtkWidget                                       *entry_row;
    char                                            *shown_state;     // see describe_shown_state()
    int                                              sway_bar_height; // 0 until known, or when sway sizes its bar to its font
    GtkSizeGroup                                    *tab_widths;      // every tab equally wide, renewed with the tabs
};

static char *
format_window_label(
    const char                     *label_format,
    const struct compositor_window *window
)
{
    const struct window_label_values values = {
        .name       = window->application_name,
        .process_id = window->process_id,
        .title      = window->title,
        .workspace  = window->workspace_name,
    };

    return window_label_format_expand(label_format, &values);
}

static char *
format_entry_label(
    struct workspace_window_bar_panel *panel,
    const struct compositor_window    *window
)
{
    return format_window_label(panel->settings->label_format, window);
}

/* The entry's rectangle in ancestor's coordinates. */
static GdkRectangle
place_within(
    GtkWidget *entry_widget,
    GtkWidget *ancestor
)
{
    graphene_rect_t bounds = GRAPHENE_RECT_INIT(0, 0, 0, 0);

    if (!gtk_widget_compute_bounds(entry_widget, ancestor, &bounds)) {
        return (GdkRectangle){0};
    }

    return (GdkRectangle){(int)bounds.origin.x, (int)bounds.origin.y, (int)bounds.size.width, (int)bounds.size.height};
}

/* GDK numbers buttons from 1: left, middle, right. */
static void
handle_entry_released(
    GtkGestureClick *click_gesture,
    int              press_count,
    double           pointer_x,
    double           pointer_y,
    void            *user_data
)
{
    struct workspace_window_bar_panel *panel        = user_data;
    GtkWidget                         *entry_widget = gtk_event_controller_get_widget(GTK_EVENT_CONTROLLER(click_gesture));
    int64_t                           *container_id = g_object_get_data(G_OBJECT(entry_widget), container_id_data_key);
    int          mouse_button  = (int)gtk_gesture_single_get_current_button(GTK_GESTURE_SINGLE(click_gesture)) - 1;
    GtkWidget   *menu_parent   = gtk_window_get_child(GTK_WINDOW(gtk_widget_get_root(entry_widget)));
    GdkRectangle menu_position = place_within(entry_widget, menu_parent);

    panel->handler->handle_window_clicked(panel->user_data, *container_id, mouse_button, menu_parent, &menu_position);
}

static void
remember_container_id(
    GtkWidget *entry_widget,
    int64_t    container_id
)
{
    int64_t *stored_id = g_new(int64_t, 1);

    *stored_id = container_id;

    g_object_set_data_full(G_OBJECT(entry_widget), container_id_data_key, stored_id, g_free);
}

/* Button 0 lets the gesture report every mouse button. */
static void
listen_to_every_mouse_button(
    struct workspace_window_bar_panel *panel,
    GtkWidget                         *entry_widget
)
{
    GtkGesture *click_gesture = gtk_gesture_click_new();

    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(click_gesture), 0);
    g_signal_connect(click_gesture, "released", G_CALLBACK(handle_entry_released), panel);
    gtk_widget_add_controller(entry_widget, GTK_EVENT_CONTROLLER(click_gesture));
}

static void
style_window_entry(
    GtkWidget                      *entry_widget,
    const struct compositor_window *window,
    const char                     *entry_class_name
)
{
    gtk_widget_set_focusable(entry_widget, FALSE);
    gtk_widget_add_css_class(entry_widget, entry_class_name);

    if (window->has_keyboard_focus) {
        gtk_widget_add_css_class(entry_widget, "focused-window");
    }

    if (window->is_urgent) {
        gtk_widget_add_css_class(entry_widget, "urgent-window");
    }
}

static GtkWidget *
create_window_button(
    struct workspace_window_bar_panel *panel,
    const struct compositor_window    *window
)
{
    g_autofree char *entry_label = format_entry_label(panel, window);

    GtkWidget *entry_button = gtk_button_new_with_label(entry_label);

    remember_container_id(entry_button, window->container_id);
    listen_to_every_mouse_button(panel, entry_button);
    style_window_entry(entry_button, window, "bar-entry");

    return entry_button;
}

static void
handle_close_button_clicked(
    GtkButton *close_button,
    void      *user_data
)
{
    struct workspace_window_bar_panel *panel        = user_data;
    int64_t                           *container_id = g_object_get_data(G_OBJECT(close_button), container_id_data_key);

    panel->handler->handle_window_close_clicked(panel->user_data, *container_id);
}

static GtkWidget *
create_close_button(
    struct workspace_window_bar_panel *panel,
    const struct compositor_window    *window
)
{
    GtkWidget *close_button = gtk_button_new_from_icon_name("window-close-symbolic");

    gtk_widget_set_focusable(close_button, FALSE);
    gtk_widget_add_css_class(close_button, "bar-close-button");
    remember_container_id(close_button, window->container_id);
    g_signal_connect(close_button, "clicked", G_CALLBACK(handle_close_button_clicked), panel);

    return close_button;
}

/* Tabs share the bar's width and shrink, as a browser's do, instead of pushing the bar past the monitor. */
static GtkWidget *
create_tab_label(
    struct workspace_window_bar_panel *panel,
    const struct compositor_window    *window
)
{
    g_autofree char *entry_label = format_entry_label(panel, window);

    GtkWidget *tab_label = gtk_label_new(entry_label);

    gtk_label_set_ellipsize(GTK_LABEL(tab_label), PANGO_ELLIPSIZE_END);
    gtk_label_set_width_chars(GTK_LABEL(tab_label), MINIMUM_TAB_LABEL_CHARACTERS);
    gtk_label_set_max_width_chars(GTK_LABEL(tab_label), MAXIMUM_TAB_LABEL_CHARACTERS);
    gtk_widget_set_hexpand(tab_label, TRUE);

    return tab_label;
}

static GtkWidget *
create_tab_contents(
    struct workspace_window_bar_panel *panel,
    const struct compositor_window    *window
)
{
    GtkWidget *window_tab = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    gtk_box_append(GTK_BOX(window_tab), create_tab_label(panel, window));

    if (panel->settings->shows_close_buttons) {
        gtk_box_append(GTK_BOX(window_tab), create_close_button(panel, window));
    }

    return window_tab;
}

static GtkWidget *
create_window_tab(
    struct workspace_window_bar_panel *panel,
    const struct compositor_window    *window
)
{
    GtkWidget *window_tab = create_tab_contents(panel, window);

    gtk_size_group_add_widget(panel->tab_widths, window_tab);
    remember_container_id(window_tab, window->container_id);
    listen_to_every_mouse_button(panel, window_tab);
    style_window_entry(window_tab, window, "bar-tab");

    return window_tab;
}

static GtkWidget *
create_window_entry(
    void                           *user_data,
    const struct compositor_window *window
)
{
    struct workspace_window_bar_panel *panel = user_data;

    if (panel->settings->shows_tabs) {
        return create_window_tab(panel, window);
    }

    return create_window_button(panel, window);
}

static void
remove_all_entries(
    struct workspace_window_bar_panel *panel
)
{
    GtkWidget *entry;

    while ((entry = gtk_widget_get_first_child(panel->entry_row)) != NULL) {
        gtk_box_remove(GTK_BOX(panel->entry_row), entry);
    }
}

/*
 * A set height wins, then the height set for sway's bar; otherwise a bottom
 * bar matches the space sway's top bar reserves, and a top bar takes its
 * natural height, as it cannot measure a bar it adds to. The default size
 * must change too, or GTK keeps 200px.
 */
static int
match_top_bar_space(
    struct workspace_window_bar_panel *panel,
    int                                top_bar_height
)
{
    if (panel->settings->is_at_top) {
        return -1;
    }

    if (top_bar_height <= 0) {
        return -1; // no top bar to match: natural height
    }

    return top_bar_height;
}

static int
choose_panel_height(
    struct workspace_window_bar_panel *panel,
    int                                top_bar_height
)
{
    if (panel->settings->height > 0) {
        return panel->settings->height;
    }

    if (panel->sway_bar_height > 0) {
        return panel->sway_bar_height;
    }

    return match_top_bar_space(panel, top_bar_height);
}

/*
 * Left to GTK, a top bar of natural height would also take its natural
 * width instead of the monitor's, so the height is measured and set.
 */
static int
measure_natural_height(
    struct workspace_window_bar_panel *panel
)
{
    int natural_height = 0;

    gtk_widget_set_size_request(panel->entry_row, -1, -1);
    gtk_widget_measure(panel->entry_row, GTK_ORIENTATION_VERTICAL, -1, NULL, &natural_height, NULL, NULL);

    return natural_height;
}

static void
apply_panel_height(
    struct workspace_window_bar_panel *panel,
    int                                top_bar_height
)
{
    int panel_height = choose_panel_height(panel, top_bar_height);

    if (panel_height < 0) {
        panel_height = measure_natural_height(panel);
    }

    gtk_widget_set_size_request(panel->entry_row, -1, panel_height);
    gtk_window_set_default_size(panel->window, -1, panel_height);
}

static void
append_window_state(
    struct workspace_window_bar_panel *panel,
    GString                           *state,
    const struct compositor_window    *window
)
{
    g_autofree char *entry_label = format_entry_label(panel, window);

    g_string_append_printf(
        state,
        "%" G_GINT64_FORMAT ":%d:%d:%s\n",
        window->container_id,
        window->has_keyboard_focus,
        window->is_urgent,
        entry_label
    );
}

static void
append_group_state(
    struct workspace_window_bar_panel *panel,
    GString                           *state,
    const struct window_tab_group     *group
)
{
    g_string_append_printf(state, "group:%d\n", (int)group->arrangement);

    for (guint i = 0; i < group->windows->len; i++) {
        append_window_state(panel, state, g_ptr_array_index(group->windows, i));
    }
}

static void
append_workspace_state(
    struct workspace_window_bar_panel *panel,
    GString                           *state,
    const struct window_tab_workspace *workspace
)
{
    g_string_append_printf(state, "workspace:%d:%s\n", workspace->is_shown, workspace->workspace_name);

    for (guint i = 0; i < workspace->groups->len; i++) {
        append_group_state(panel, state, g_ptr_array_index(workspace->groups, i));
    }
}

/* Everything the panel draws, in one string, so an unchanged state skips the rebuild. */
static char *
describe_shown_state(
    struct workspace_window_bar_panel *panel,
    const struct compositor_output    *output,
    struct window_tab_strip           *strip
)
{
    GString   *state      = g_string_new(NULL);
    GPtrArray *workspaces = window_tab_strip_grouping_get_workspaces(strip);

    g_string_append_printf(state, "%d %d\n", output->space_reserved_above_workspace, panel->sway_bar_height);

    for (guint i = 0; i < workspaces->len; i++) {
        append_workspace_state(panel, state, g_ptr_array_index(workspaces, i));
    }

    return g_string_free(state, FALSE);
}

static void
renew_tab_widths(
    struct workspace_window_bar_panel *panel
)
{
    g_clear_object(&panel->tab_widths);

    panel->tab_widths = gtk_size_group_new(GTK_SIZE_GROUP_HORIZONTAL);
}

/* Windows in opening order are not sorted by workspace, so names would mislead. */
static bool
shows_workspace_names(
    const struct workspace_window_bar_settings *settings
)
{
    if (settings->keeps_opening_order) {
        return false;
    }

    return settings->lists_every_workspace;
}

static bool
separates_groups(
    const struct workspace_window_bar_settings *settings
)
{
    if (settings->keeps_opening_order) {
        return false;
    }

    return settings->shows_tabs;
}

static void
rebuild_entries(
    struct workspace_window_bar_panel *panel,
    const struct compositor_output    *output,
    struct window_tab_strip           *strip
)
{
    const struct workspace_window_bar_tab_strip_layout layout = {
        .create_window_entry   = create_window_entry,
        .user_data             = panel,
        .shows_workspace_names = shows_workspace_names(panel->settings),
        .separates_groups      = separates_groups(panel->settings),
    };

    remove_all_entries(panel);
    renew_tab_widths(panel);
    workspace_window_bar_tab_strip_fill(panel->entry_row, strip, &layout);
    apply_panel_height(panel, output->space_reserved_above_workspace);
}

/* Takes ownership of new_state. */
static bool
replace_shown_state(
    struct workspace_window_bar_panel *panel,
    char                              *new_state
)
{
    if (g_strcmp0(new_state, panel->shown_state) == 0) {
        g_free(new_state);
        return false; // most tree updates change nothing this panel shows
    }

    g_free(panel->shown_state);

    panel->shown_state = new_state;

    return true;
}

static void
show_nothing(
    struct workspace_window_bar_panel *panel
)
{
    if (replace_shown_state(panel, g_strdup(""))) {
        remove_all_entries(panel);
    }
}

static void
show_strip(
    struct workspace_window_bar_panel *panel,
    const struct compositor_output    *output,
    struct window_tab_strip           *strip
)
{
    if (replace_shown_state(panel, describe_shown_state(panel, output, strip))) {
        rebuild_entries(panel, output, strip);
    }
}

static struct window_tab_strip *
arrange_listed_windows(
    struct workspace_window_bar_panel   *panel,
    const struct compositor_window_tree *tree,
    const struct compositor_output      *output
)
{
    const struct window_tab_strip_selection selection = {
        .output  = panel->settings->lists_every_workspace ? NULL : output,
        .listing = panel->settings->listing,
    };

    if (panel->settings->keeps_opening_order) {
        return window_tab_strip_grouping_list_as_opened(tree, &selection);
    }

    return window_tab_strip_grouping_arrange(tree, &selection);
}

static const struct compositor_window *
find_fullscreen_window(
    const struct compositor_output *output
)
{
    for (guint i = 0; i < output->windows_on_visible_workspace->len; i++) {
        const struct compositor_window *window = g_ptr_array_index(output->windows_on_visible_workspace, i);

        if (window->is_fullscreen) {
            return window;
        }
    }

    return NULL;
}

/* The strip names the fullscreen window on the panel's monitor, if any; output is NULL when unknown. */
static void
show_fullscreen_window(
    struct workspace_window_bar_panel *panel,
    const struct compositor_output    *output
)
{
    if (panel->fullscreen_strip == NULL) {
        return;
    }

    const struct compositor_window *window = output != NULL ? find_fullscreen_window(output) : NULL;

    g_autofree char *label = window != NULL ? format_window_label(panel->settings->fullscreen_label_format, window) : NULL;

    workspace_window_bar_fullscreen_strip_show_label(panel->fullscreen_strip, label);
}

static bool
workspace_lists_windows(
    const struct window_tab_workspace *workspace
)
{
    for (guint i = 0; i < workspace->groups->len; i++) {
        const struct window_tab_group *group = g_ptr_array_index(workspace->groups, i);

        if (group->windows->len > 0) {
            return true;
        }
    }

    return false;
}

/* The opening order keeps one group even when it holds no window. */
static bool
strip_lists_windows(
    struct window_tab_strip *strip
)
{
    GPtrArray *workspaces = window_tab_strip_grouping_get_workspaces(strip);

    for (guint i = 0; i < workspaces->len; i++) {
        if (workspace_lists_windows(g_ptr_array_index(workspaces, i))) {
            return true;
        }
    }

    return false;
}

/* An empty bar can give its space back to the windows; the space follows the bar's window. */
static void
show_panel_if_listing(
    struct workspace_window_bar_panel *panel,
    bool                               lists_windows
)
{
    if (!panel->settings->hides_when_empty) {
        return;
    }

    gtk_widget_set_visible(GTK_WIDGET(panel->window), lists_windows);
}

void
workspace_window_bar_panel_show_windows(
    struct workspace_window_bar_panel   *panel,
    const struct compositor_window_tree *tree
)
{
    const struct compositor_output *output = compositor_window_tree_find_output_by_name(
        tree,
        workspace_window_bar_panel_get_output_name(panel)
    );

    show_fullscreen_window(panel, output);

    if (output == NULL) {
        show_nothing(panel);
        show_panel_if_listing(panel, false);
        return;
    }

    struct window_tab_strip *strip = arrange_listed_windows(panel, tree, output);

    show_strip(panel, output, strip);
    show_panel_if_listing(panel, strip_lists_windows(strip));
    window_tab_strip_grouping_destroy(strip);
}

void
workspace_window_bar_panel_set_sway_bar_height(
    struct workspace_window_bar_panel *panel,
    int                                sway_bar_height
)
{
    panel->sway_bar_height = sway_bar_height;
}

const char *
workspace_window_bar_panel_get_output_name(
    struct workspace_window_bar_panel *panel
)
{
    return gdk_monitor_get_connector(panel->monitor);
}

static enum layer_shell_window_edges
bar_edge_for(
    const struct workspace_window_bar_settings *settings
)
{
    return settings->is_at_top ? LAYER_SHELL_WINDOW_EDGE_TOP : LAYER_SHELL_WINDOW_EDGE_BOTTOM;
}

static unsigned int
anchored_edges_for(
    const struct workspace_window_bar_settings *settings
)
{
    return LAYER_SHELL_WINDOW_EDGE_LEFT | LAYER_SHELL_WINDOW_EDGE_RIGHT | bar_edge_for(settings);
}

/* The overlay layer is the only one above fullscreen windows, so a bar listing them stays in view. */
static GtkLayerShellLayer
bar_layer_for(
    const struct workspace_window_bar_settings *settings
)
{
    if (settings->listing == WINDOW_TAB_STRIP_LISTS_FULLSCREEN_WINDOWS) {
        return GTK_LAYER_SHELL_LAYER_OVERLAY;
    }

    return GTK_LAYER_SHELL_LAYER_BOTTOM;
}

static GtkWindow *
create_edge_window(
    GtkApplication                             *application,
    GdkMonitor                                 *monitor,
    const struct workspace_window_bar_settings *settings
)
{
    const struct layer_shell_window_options window_options = {
        .surface_namespace = "bar",
        .layer             = bar_layer_for(settings),
        .monitor           = monitor,
        .anchored_edges    = anchored_edges_for(settings),
        .space_reservation = LAYER_SHELL_WINDOW_RESERVE_NO_SPACE, // the innermost edge panel space reserves it
        .keyboard_mode     = GTK_LAYER_SHELL_KEYBOARD_MODE_NONE,
    };

    GtkWindow *window = layer_shell_window_create(application, &window_options);

    gtk_widget_add_css_class(GTK_WIDGET(window), "bar");

    return window;
}

static void
attach_entry_row(
    struct workspace_window_bar_panel *panel
)
{
    panel->entry_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    gtk_window_set_child(panel->window, panel->entry_row);
    gtk_window_present(panel->window);
}

static struct workspace_window_bar_fullscreen_strip *
create_fullscreen_strip(
    GtkApplication                             *application,
    GdkMonitor                                 *monitor,
    const struct workspace_window_bar_settings *settings
)
{
    if (!settings->shows_fullscreen_strip) {
        return NULL;
    }

    return workspace_window_bar_fullscreen_strip_create(application, monitor);
}

struct workspace_window_bar_panel *
workspace_window_bar_panel_create(
    GtkApplication                                  *application,
    GdkMonitor                                      *monitor,
    const struct workspace_window_bar_settings      *settings,
    const struct workspace_window_bar_panel_handler *handler,
    void                                            *user_data
)
{
    struct workspace_window_bar_panel *panel = g_new0(struct workspace_window_bar_panel, 1);

    *panel = (struct workspace_window_bar_panel){
        .handler   = handler,
        .user_data = user_data,
        .settings  = settings,
        .monitor   = g_object_ref(monitor),
        .window    = create_edge_window(application, monitor, settings),
    };

    panel->space            = innermost_edge_panel_space_create(application, panel->window, monitor, bar_edge_for(settings));
    panel->fullscreen_strip = create_fullscreen_strip(application, monitor, settings);

    attach_entry_row(panel);

    return panel;
}

/* The space follows the bar window, so it goes first. */
static void
destroy_panel_windows(
    struct workspace_window_bar_panel *panel
)
{
    workspace_window_bar_fullscreen_strip_destroy(panel->fullscreen_strip);
    innermost_edge_panel_space_destroy(panel->space);
    gtk_window_destroy(panel->window);
}

void
workspace_window_bar_panel_destroy(
    struct workspace_window_bar_panel *panel
)
{
    if (panel == NULL) {
        return;
    }

    destroy_panel_windows(panel);
    g_clear_object(&panel->tab_widths);
    g_object_unref(panel->monitor);
    g_free(panel->shown_state);
    g_free(panel);
}
