#include <gtk/gtk.h>

#include "compositor-matched-appearance.h"
#include "compositor-state-tracker.h"
#include "network-connection-chooser-application.h"
#include "network-connection-chooser-overlay.h"
#include "network-connection-chooser-settings.h"
#include "network-connection-chooser-widget.h"
#include "network-manager-connection-overview.h"
#include "network-manager-connection-requests.h"

struct network_connection_chooser_application {
    const struct network_connection_chooser_options *options;
    GtkApplication                                  *gtk_application;
    bool                                             started_successfully;

    struct network_connection_chooser_settings *settings;
    struct compositor_state_tracker            *compositor_state;
    struct compositor_matched_appearance       *appearance;
    GDBusConnection                            *system_bus;
    struct network_connection_overview_watch   *overview_watch;
    struct network_connection_requests         *requests;
    struct network_connection_chooser          *chooser;
    struct network_connection_chooser_overlay  *overlay; // NULL until the compositor's first window tree
};

static void
quit(
    struct network_connection_chooser_application *chooser_program
)
{
    g_application_quit(G_APPLICATION(chooser_program->gtk_application));
}

static const struct network_connection_overview *
current_overview(
    struct network_connection_chooser_application *chooser_program
)
{
    return network_connection_overview_watch_get(chooser_program->overview_watch);
}

/* ---- running the settings */

static void
spawn_detached(
    char      **arguments,
    const char *command_line
)
{
    g_autoptr(GError) error = NULL;

    GSpawnFlags flags = G_SPAWN_SEARCH_PATH | G_SPAWN_STDIN_FROM_DEV_NULL | G_SPAWN_STDOUT_TO_DEV_NULL;

    if (!g_spawn_async(NULL, arguments, NULL, flags, NULL, NULL, NULL, &error)) {
        g_message("Cannot run \"%s\": %s", command_line, error->message);
    }
}

/* Without a shell. */
static void
spawn_settings_command(
    const char *command_line
)
{
    g_autoptr(GError) error     = NULL;
    g_auto(GStrv)     arguments = NULL;

    if (!g_shell_parse_argv(command_line, NULL, &arguments, &error)) {
        g_message("Cannot read the settings command \"%s\": %s", command_line, error->message);
        return;
    }

    spawn_detached(arguments, command_line);
}

/* The settings take over, as on Windows: the chooser closes. */
static void
open_settings(
    struct network_connection_chooser_application *chooser_program
)
{
    const char *command_line = chooser_program->settings->settings_command;

    if (command_line[0] == '\0') {
        return;
    }

    spawn_settings_command(command_line);
    quit(chooser_program);
}

/* ---- what the person asks for */

static void
handle_wireless_switched(
    void *user_data,
    bool  is_enabled
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    network_connection_requests_set_wireless_enabled(chooser_program->requests, is_enabled);
}

static void
join_new_network(
    struct network_connection_chooser_application *chooser_program,
    const char                                    *attempt_key,
    const struct wireless_network                 *network,
    const char                                    *password,
    bool                                           connects_automatically
)
{
    const struct wireless_profile_details details = {
        .ssid                   = network->ssid,
        .name                   = network->display_name,
        .security               = network->security,
        .password               = password,
        .connects_automatically = connects_automatically,
    };

    network_connection_requests_join_wireless_network(
        chooser_program->requests,
        attempt_key,
        &details,
        current_overview(chooser_program)->wireless_device_path,
        network->access_point_path
    );
}

/* A saved network with a newly typed password gets the password saved first. */
static void
connect_saved_network(
    struct network_connection_chooser_application *chooser_program,
    const char                                    *attempt_key,
    const struct wireless_network                 *network,
    const char                                    *password
)
{
    const char *device_path = current_overview(chooser_program)->wireless_device_path;

    if (password != NULL) {
        network_connection_requests_replace_password(
            chooser_program->requests,
            attempt_key,
            network->saved_profile_path,
            password,
            device_path
        );

        return;
    }

    network_connection_requests_activate_profile(
        chooser_program->requests,
        attempt_key,
        network->saved_profile_path,
        device_path
    );
}

static void
handle_wireless_connect(
    void                          *user_data,
    const struct wireless_network *network,
    const char                    *password,
    bool                           connects_automatically
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    g_autofree char *attempt_key = network_connection_chooser_wireless_attempt_key(network);

    if (network->saved_profile_path != NULL) {
        connect_saved_network(chooser_program, attempt_key, network, password);
        return;
    }

    join_new_network(chooser_program, attempt_key, network, password, connects_automatically);
}

/* As on Windows, the network is not joined again by itself until it is chosen again. */
static void
handle_wireless_disconnect(
    void                          *user_data,
    const struct wireless_network *network
)
{
    struct network_connection_chooser_application *chooser_program = user_data;
    const char                                    *device_path     = current_overview(chooser_program)->wireless_device_path;

    if (device_path != NULL) {
        network_connection_requests_disconnect_device(chooser_program->requests, device_path);
    }
}

static void
handle_wireless_forget(
    void                          *user_data,
    const struct wireless_network *network
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    if (network->saved_profile_path != NULL) {
        network_connection_requests_forget_profile(chooser_program->requests, network->saved_profile_path);
    }
}

static void
handle_profile_toggle(
    void                                    *user_data,
    const struct network_connection_profile *profile
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    g_autofree char *attempt_key = network_connection_chooser_profile_attempt_key(profile);

    if (profile->active_connection_path != NULL) {
        network_connection_requests_deactivate(chooser_program->requests, profile->active_connection_path);
        return;
    }

    network_connection_requests_activate_profile(chooser_program->requests, attempt_key, profile->settings_path, NULL);
}

static void
scan_for_networks(
    struct network_connection_chooser_application *chooser_program
)
{
    const char *device_path = current_overview(chooser_program)->wireless_device_path;

    if (device_path != NULL) {
        network_connection_requests_scan(chooser_program->requests, device_path);
    }
}

static void
handle_scan(
    void *user_data
)
{
    scan_for_networks(user_data);
}

static void
handle_open_settings(
    void *user_data
)
{
    open_settings(user_data);
}

static const struct network_connection_chooser_handler chooser_handler = {
    .handle_wireless_switched   = handle_wireless_switched,
    .handle_wireless_connect    = handle_wireless_connect,
    .handle_wireless_disconnect = handle_wireless_disconnect,
    .handle_wireless_forget     = handle_wireless_forget,
    .handle_profile_toggle      = handle_profile_toggle,
    .handle_scan                = handle_scan,
    .handle_open_settings       = handle_open_settings,
};

/* ---- what NetworkManager reports */

static void
handle_overview_changed(
    void                                     *user_data,
    const struct network_connection_overview *overview
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    network_connection_chooser_show_overview(chooser_program->chooser, overview);
}

static const struct network_connection_overview_handler overview_handler = {
    .handle_overview_changed = handle_overview_changed,
};

static void
handle_attempt_finished(
    void                                   *user_data,
    const char                             *attempt_key,
    enum network_connection_attempt_outcome outcome,
    const char                             *message
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    network_connection_chooser_report_attempt(chooser_program->chooser, attempt_key, outcome, message);
}

static void
handle_request_failed(
    void       *user_data,
    const char *message
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    network_connection_chooser_report_problem(chooser_program->chooser, message);
}

static const struct network_connection_requests_handler requests_handler = {
    .handle_attempt_finished = handle_attempt_finished,
    .handle_request_failed   = handle_request_failed,
};

/* ---- the overlay */

static const struct compositor_output *
find_output(
    struct network_connection_chooser_application *chooser_program,
    const char                                    *connector_name
)
{
    const struct compositor_window_tree *tree = compositor_state_tracker_get_window_tree(chooser_program->compositor_state);

    if (tree == NULL) {
        return NULL;
    }

    return compositor_window_tree_find_output_by_name(tree, connector_name);
}

static int
space_reserved_below(
    const struct compositor_output *output
)
{
    int output_bottom    = output->output_area.y + output->output_area.height;
    int workspace_bottom = output->workspace_area.y + output->workspace_area.height;

    return output_bottom - workspace_bottom;
}

static void
find_reserved_space(
    void       *user_data,
    const char *connector_name,
    int        *above,
    int        *below
)
{
    const struct compositor_output *output = find_output(user_data, connector_name);

    if (output == NULL) {
        return;
    }

    *above = output->space_reserved_above_workspace;
    *below = space_reserved_below(output);
}

static const char *
find_focused_connector(
    void *user_data
)
{
    struct network_connection_chooser_application *chooser_program = user_data;
    const struct compositor_window_tree *tree   = compositor_state_tracker_get_window_tree(chooser_program->compositor_state);
    const struct compositor_output      *output = tree == NULL ? NULL : compositor_window_tree_find_focused_output(tree);

    return output == NULL ? NULL : output->output_name;
}

static void
handle_panel_shown(
    void *user_data
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    network_connection_chooser_focus(chooser_program->chooser);
}

static void
handle_dismissed(
    void *user_data
)
{
    quit(user_data);
}

static const struct network_connection_chooser_overlay_handler overlay_handler = {
    .find_reserved_space    = find_reserved_space,
    .find_focused_connector = find_focused_connector,
    .handle_panel_shown     = handle_panel_shown,
    .handle_dismissed       = handle_dismissed,
};

static void
show_overlay(
    struct network_connection_chooser_application *chooser_program
)
{
    chooser_program->overlay = network_connection_chooser_overlay_show(
        chooser_program->gtk_application,
        network_connection_chooser_get_widget(chooser_program->chooser),
        chooser_program->settings->panel_width,
        &overlay_handler,
        chooser_program
    );
}

/* ---- the compositor */

/* The panel waits for the first tree: it needs the bars' sizes to open next to them. */
static void
handle_window_tree_updated(
    void                                *user_data,
    const struct compositor_window_tree *tree
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    if (chooser_program->overlay == NULL) {
        show_overlay(chooser_program);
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
    quit(user_data);
}

static const struct compositor_state_tracker_handler compositor_state_handler = {
    .handle_window_tree_updated = handle_window_tree_updated,
    .handle_key_binding_command = ignore_key_binding_command,
    .handle_compositor_gone     = handle_compositor_gone,
};

static bool
connect_to_compositor(
    struct network_connection_chooser_application *chooser_program
)
{
    g_autoptr(GError) error = NULL;

    chooser_program->compositor_state = compositor_state_tracker_connect(
        chooser_program->options->compositor_socket_path,
        &compositor_state_handler,
        chooser_program,
        &error
    );

    if (chooser_program->compositor_state == NULL) {
        g_printerr("Cannot connect to the compositor: %s\n", error->message);
        return false;
    }

    return true;
}

static bool
connect_to_system_bus(
    struct network_connection_chooser_application *chooser_program
)
{
    g_autoptr(GError) error = NULL;

    chooser_program->system_bus = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, &error);

    if (chooser_program->system_bus == NULL) {
        g_printerr("Cannot connect to the system bus: %s\n", error->message);
        return false;
    }

    return true;
}

static void
create_appearance(
    struct network_connection_chooser_application *chooser_program
)
{
    chooser_program->appearance = compositor_matched_appearance_create(
        gdk_display_get_default(),
        compositor_state_tracker_get_ipc_client(chooser_program->compositor_state),
        chooser_program->options->data_directory,
        "network-connection-chooser",
        chooser_program->options->style_sheet_override_path
    );

    compositor_matched_appearance_refresh(chooser_program->appearance, chooser_program->settings->follows_sway_bar);
}

static void
create_network_parts(
    struct network_connection_chooser_application *chooser_program
)
{
    int panel_width = chooser_program->settings->panel_width;

    chooser_program->chooser = network_connection_chooser_create(panel_width, &chooser_handler, chooser_program);

    chooser_program
        ->requests = network_connection_requests_create(chooser_program->system_bus, &requests_handler, chooser_program);

    chooser_program->overview_watch = network_connection_overview_watch_create(
        chooser_program->system_bus,
        &overview_handler,
        chooser_program
    );

    network_connection_chooser_show_overview(chooser_program->chooser, current_overview(chooser_program));
}

static bool
connect_everything(
    struct network_connection_chooser_application *chooser_program
)
{
    if (!connect_to_system_bus(chooser_program)) {
        return false;
    }

    return connect_to_compositor(chooser_program);
}

static void
scan_on_open(
    struct network_connection_chooser_application *chooser_program
)
{
    if (chooser_program->settings->scans_on_open) {
        scan_for_networks(chooser_program);
    }
}

static void
create_parts(
    struct network_connection_chooser_application *chooser_program
)
{
    create_appearance(chooser_program);
    create_network_parts(chooser_program);
    scan_on_open(chooser_program);
}

/* Widgets can only be created once GtkApplication has started GTK; the window comes with the first tree. */
static void
handle_activate(
    GApplication *gtk_application,
    void         *user_data
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    if (!connect_everything(chooser_program)) {
        return;
    }

    chooser_program->started_successfully = true;

    create_parts(chooser_program);
    g_application_hold(gtk_application);
}

static void
destroy_network_parts(
    struct network_connection_chooser_application *chooser_program
)
{
    g_clear_pointer(&chooser_program->requests, network_connection_requests_destroy);
    g_clear_pointer(&chooser_program->overview_watch, network_connection_overview_watch_destroy);
    g_clear_pointer(&chooser_program->chooser, network_connection_chooser_destroy);
}

/* The overlay goes while GTK still runs, before the chooser it shows; the appearance before the connection it uses. */
static void
handle_shutdown(
    GApplication *gtk_application,
    void         *user_data
)
{
    struct network_connection_chooser_application *chooser_program = user_data;

    g_clear_pointer(&chooser_program->overlay, network_connection_chooser_overlay_destroy);
    destroy_network_parts(chooser_program);
    g_clear_pointer(&chooser_program->appearance, compositor_matched_appearance_destroy);
    g_clear_pointer(&chooser_program->compositor_state, compositor_state_tracker_destroy);
    g_clear_object(&chooser_program->system_bus);
}

bool
network_connection_chooser_application_run(
    const struct network_connection_chooser_options *options
)
{
    struct network_connection_chooser_application chooser_program = {
        .options         = options,
        .gtk_application = gtk_application_new(NULL, G_APPLICATION_NON_UNIQUE),
        .settings        = network_connection_chooser_settings_load(options->configuration_override_path),
    };

    g_signal_connect(chooser_program.gtk_application, "activate", G_CALLBACK(handle_activate), &chooser_program);
    g_signal_connect(chooser_program.gtk_application, "shutdown", G_CALLBACK(handle_shutdown), &chooser_program);
    g_application_run(G_APPLICATION(chooser_program.gtk_application), 0, NULL);
    g_object_unref(chooser_program.gtk_application);
    network_connection_chooser_settings_destroy(chooser_program.settings);

    return chooser_program.started_successfully;
}
