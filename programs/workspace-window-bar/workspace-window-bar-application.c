#include <gtk/gtk.h>

#include "compositor-bar-appearance.h"
#include "compositor-matched-appearance.h"
#include "compositor-state-tracker.h"
#include "per-monitor-objects.h"
#include "window-context-menu-popover.h"
#include "window-label-format.h"
#include "workspace-window-bar-application.h"
#include "workspace-window-bar-panel.h"
#include "workspace-window-bar-settings.h"

struct workspace_window_bar_application {
    const struct workspace_window_bar_options *options;
    GtkApplication                            *gtk_application;
    bool                                       started_successfully;

    struct compositor_state_tracker      *compositor_state;
    struct workspace_window_bar_settings *settings;
    struct compositor_matched_appearance *appearance;
    struct per_monitor_objects           *panels;          // struct workspace_window_bar_panel per monitor
    int                                   sway_bar_height; // set in sway's bar configuration; 0 when none
};

static void
show_current_windows(
    struct workspace_window_bar_application *bar,
    struct workspace_window_bar_panel       *panel
)
{
    workspace_window_bar_panel_show_windows(panel, compositor_state_tracker_get_window_tree(bar->compositor_state));
}

/* Where a click on a window entry happened, for actions that open a menu. */
struct window_entry_click {
    int64_t             container_id;
    GtkWidget          *menu_parent;
    const GdkRectangle *menu_position;
};

static void
open_window_menu(
    struct workspace_window_bar_application *bar,
    const struct window_entry_click         *click
)
{
    const struct compositor_window_tree *tree   = compositor_state_tracker_get_window_tree(bar->compositor_state);
    const struct compositor_window      *window = compositor_window_tree_find_window(tree, click->container_id);

    if (window == NULL) {
        return;
    }

    window_context_menu_popover_show(
        click->menu_parent,
        click->menu_position,
        window_context_menu_target_create(window, "/proc"),
        compositor_state_tracker_get_ipc_client(bar->compositor_state),
        NULL,
        NULL
    );
}

static void
perform_click_action(
    struct workspace_window_bar_application *bar,
    enum workspace_window_bar_click_action   action,
    const struct window_entry_click         *click
)
{
    if (action == WORKSPACE_WINDOW_BAR_CLICK_FOCUSES) {
        compositor_state_tracker_focus_window(bar->compositor_state, click->container_id);
    }

    if (action == WORKSPACE_WINDOW_BAR_CLICK_CLOSES) {
        compositor_state_tracker_close_window(bar->compositor_state, click->container_id);
    }

    if (action == WORKSPACE_WINDOW_BAR_CLICK_OPENS_MENU) {
        open_window_menu(bar, click);
    }
}

/* Buttons beyond the right one, such as side buttons, do nothing. */
static void
handle_window_clicked(
    void               *user_data,
    int64_t             container_id,
    int                 mouse_button,
    GtkWidget          *menu_parent,
    const GdkRectangle *menu_position
)
{
    struct workspace_window_bar_application *bar   = user_data;
    const struct window_entry_click          click = {container_id, menu_parent, menu_position};

    if (mouse_button < 0) {
        return;
    }

    if (mouse_button >= WORKSPACE_WINDOW_BAR_MOUSE_BUTTON_COUNT) {
        return;
    }

    perform_click_action(bar, bar->settings->click_actions[mouse_button], &click);
}

static void
handle_window_close_clicked(
    void   *user_data,
    int64_t container_id
)
{
    struct workspace_window_bar_application *bar = user_data;

    compositor_state_tracker_close_window(bar->compositor_state, container_id);
}

static const struct workspace_window_bar_panel_handler panel_handler = {
    .handle_window_clicked       = handle_window_clicked,
    .handle_window_close_clicked = handle_window_close_clicked,
};

static void *
create_panel_for_monitor(
    void       *user_data,
    GdkMonitor *monitor
)
{
    struct workspace_window_bar_application *bar = user_data;
    struct workspace_window_bar_panel
        *panel = workspace_window_bar_panel_create(bar->gtk_application, monitor, bar->settings, &panel_handler, bar);

    workspace_window_bar_panel_set_sway_bar_height(panel, bar->sway_bar_height);
    show_current_windows(bar, panel);

    return panel;
}

static void
destroy_panel(
    void *user_data,
    void *object
)
{
    workspace_window_bar_panel_destroy(object);
}

static const struct per_monitor_objects_handler panels_handler = {
    .create_object_for_monitor = create_panel_for_monitor,
    .destroy_object            = destroy_panel,
    .handle_monitors_changed   = NULL,
};

static void
handle_window_tree_updated(
    void                                *user_data,
    const struct compositor_window_tree *tree
)
{
    struct workspace_window_bar_application *bar = user_data;

    if (bar->panels == NULL) {
        return; // the panels are created after the first update
    }

    for (guint i = 0; i < per_monitor_objects_count(bar->panels); i++) {
        show_current_windows(bar, per_monitor_objects_get_object(bar->panels, i));
    }
}

static void
ignore_key_binding_command(
    void       *user_data,
    const char *command
)
{}

static void
handle_compositor_gone(
    void *user_data
)
{
    struct workspace_window_bar_application *bar = user_data;

    g_application_quit(G_APPLICATION(bar->gtk_application));
}

static void
show_sway_bar_height(
    struct workspace_window_bar_application *bar,
    struct workspace_window_bar_panel       *panel
)
{
    workspace_window_bar_panel_set_sway_bar_height(panel, bar->sway_bar_height);
    show_current_windows(bar, panel);
}

/* The panels match the height set for sway's bar; appearance is NULL without a bar. */
static void
handle_sway_bar_appearance(
    struct compositor_bar_appearance *appearance,
    void                             *user_data
)
{
    struct workspace_window_bar_application *bar = user_data;

    bar->sway_bar_height = appearance != NULL ? appearance->bar_height : 0;

    compositor_bar_appearance_destroy(appearance);

    if (bar->panels == NULL) {
        return; // the bar is being turned off
    }

    for (guint i = 0; i < per_monitor_objects_count(bar->panels); i++) {
        show_sway_bar_height(bar, per_monitor_objects_get_object(bar->panels, i));
    }
}

static bool
labels_show_window_titles(
    const struct workspace_window_bar_settings *settings
)
{
    if (window_label_format_uses_title(settings->label_format)) {
        return true;
    }

    if (!settings->shows_fullscreen_strip) {
        return false;
    }

    return window_label_format_uses_title(settings->fullscreen_label_format);
}

/* Fullscreen windows get the strip and lose their title bar, which titled-windows looks at. */
static bool
follows_fullscreen_windows(
    const struct workspace_window_bar_settings *settings
)
{
    if (settings->shows_fullscreen_strip) {
        return true;
    }

    return settings->leaves_out_titled_windows;
}

/* Settings decide what the tracker must follow and how the panels look. */
static void
apply_settings(
    struct workspace_window_bar_application *bar
)
{
    bool labels_show_titles = labels_show_window_titles(bar->settings);

    compositor_state_tracker_follow_title_changes(bar->compositor_state, labels_show_titles);
    compositor_state_tracker_follow_fullscreen_changes(bar->compositor_state, follows_fullscreen_windows(bar->settings));
    compositor_matched_appearance_refresh(bar->appearance, bar->settings->follows_sway_bar);
    compositor_bar_appearance_request(
        compositor_state_tracker_get_ipc_client(bar->compositor_state),
        handle_sway_bar_appearance,
        bar
    );
}

/* One panel per monitor, following the current settings. */
static void
show_panels(
    struct workspace_window_bar_application *bar
)
{
    bar->panels = per_monitor_objects_create(gdk_display_get_default(), &panels_handler, bar);

    apply_settings(bar);
}

/* Panels hold a pointer to the settings, so they are rebuilt around the new ones. Turning the bar off quits. */
static void
reload_settings(
    struct workspace_window_bar_application *bar
)
{
    g_clear_pointer(&bar->panels, per_monitor_objects_destroy);
    workspace_window_bar_settings_destroy(bar->settings);

    bar->settings = workspace_window_bar_settings_load(bar->options->configuration_override_path);

    if (!bar->settings->is_enabled) {
        g_application_quit(G_APPLICATION(bar->gtk_application));
        return; // the compositor starts the bar again on the reload that turns it back on
    }

    show_panels(bar);
}

static void
handle_compositor_configuration_reloaded(
    void *user_data
)
{
    struct workspace_window_bar_application *bar = user_data;

    replaced_executable_restart_if_replaced(bar->options->executable_restart);
    reload_settings(bar);
}

static const struct compositor_state_tracker_handler compositor_state_handler = {
    .handle_window_tree_updated               = handle_window_tree_updated,
    .handle_key_binding_command               = ignore_key_binding_command,
    .handle_compositor_gone                   = handle_compositor_gone,
    .handle_compositor_configuration_reloaded = handle_compositor_configuration_reloaded,
};

static bool
connect_to_compositor(
    struct workspace_window_bar_application *bar
)
{
    const char *socket_path = bar->options->compositor_socket_path;
    GError     *error       = NULL;

    bar->compositor_state = compositor_state_tracker_connect(socket_path, &compositor_state_handler, bar, &error);

    if (bar->compositor_state == NULL) {
        g_printerr("Cannot connect to the compositor: %s\n", error->message);
        g_error_free(error);
    }

    return bar->compositor_state != NULL;
}

static void
create_appearance(
    struct workspace_window_bar_application *bar,
    GdkDisplay                              *display
)
{
    bar->appearance = compositor_matched_appearance_create(
        display,
        compositor_state_tracker_get_ipc_client(bar->compositor_state),
        bar->options->data_directory,
        "workspace-window-bar",
        bar->options->style_sheet_override_path
    );
}

/* Widgets can only be created once GtkApplication has started GTK. */
static void
handle_activate(
    GApplication *gtk_application,
    void         *user_data
)
{
    struct workspace_window_bar_application *bar = user_data;

    if (!connect_to_compositor(bar)) {
        return;
    }

    bar->started_successfully = true;

    create_appearance(bar, gdk_display_get_default());
    reload_settings(bar);

    /* Panels come and go with monitors; keep running without any. */
    g_application_hold(gtk_application);
}

/* Panels must go while GTK still runs; the appearance goes before the connection it uses. */
static void
handle_shutdown(
    GApplication *gtk_application,
    void         *user_data
)
{
    struct workspace_window_bar_application *bar = user_data;

    g_clear_pointer(&bar->panels, per_monitor_objects_destroy);
    g_clear_pointer(&bar->appearance, compositor_matched_appearance_destroy);
    g_clear_pointer(&bar->compositor_state, compositor_state_tracker_destroy);
    g_clear_pointer(&bar->settings, workspace_window_bar_settings_destroy);
}

/* Checked before GTK starts, so a turned-off bar costs nothing on each reload. */
static bool
bar_is_enabled(
    const struct workspace_window_bar_options *options
)
{
    struct workspace_window_bar_settings *settings   = workspace_window_bar_settings_load(options->configuration_override_path);
    bool                                  is_enabled = settings->is_enabled;

    workspace_window_bar_settings_destroy(settings);

    return is_enabled;
}

static bool
run_gtk_application(
    const struct workspace_window_bar_options *options
)
{
    struct workspace_window_bar_application bar = {
        .options         = options,
        .gtk_application = gtk_application_new(NULL, G_APPLICATION_NON_UNIQUE),
    };

    g_signal_connect(bar.gtk_application, "activate", G_CALLBACK(handle_activate), &bar);
    g_signal_connect(bar.gtk_application, "shutdown", G_CALLBACK(handle_shutdown), &bar);
    g_application_run(G_APPLICATION(bar.gtk_application), 0, NULL);
    g_object_unref(bar.gtk_application);

    return bar.started_successfully;
}

bool
workspace_window_bar_application_run(
    const struct workspace_window_bar_options *options
)
{
    if (!bar_is_enabled(options)) {
        return true;
    }

    return run_gtk_application(options);
}
