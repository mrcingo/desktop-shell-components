#include <glib.h>

#include "compositor-output-follower.h"
#include "compositor-output-position-commands.h"
#include "display-arrangement-keeper-application.h"
#include "display-arrangement-settings.h"
#include "saved-display-arrangements.h"

struct display_arrangement_keeper {
    const struct display_arrangement_keeper_options *options;
    GMainLoop                                       *main_loop;
    struct compositor_output_follower               *follower;
    struct display_arrangement_settings             *settings;

    struct compositor_output_list *outputs_before_last_move; // to notice a move the compositor did not make
};

static struct compositor_output_list *
build_layout_from(
    const struct display_arrangement_keeper *keeper,
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
)
{
    if (keeper->settings->restores_unlocked_arrangements) {
        return saved_display_arrangements_build_remembered_layout(arrangements, outputs);
    }

    return saved_display_arrangements_build_locked_layout(arrangements, outputs);
}

static struct compositor_output_list *
build_locked_layout(
    const struct display_arrangement_keeper *keeper,
    const struct compositor_output_list     *outputs
)
{
    struct saved_display_arrangements *arrangements = saved_display_arrangements_load(keeper->options->saved_arrangements_path);
    struct compositor_output_list     *layout       = build_layout_from(keeper, arrangements, outputs);

    saved_display_arrangements_destroy(arrangements);

    return layout;
}

/* NULL when these monitors are not locked or already in place. */
static char *
build_restoring_commands(
    const struct display_arrangement_keeper *keeper,
    const struct compositor_output_list     *outputs
)
{
    struct compositor_output_list *layout = build_locked_layout(keeper, outputs);

    if (layout == NULL) {
        return NULL;
    }

    char *commands = compositor_output_position_commands_build(layout, outputs);

    compositor_output_list_destroy(layout);

    return commands;
}

/* Moving again after a move that changed nothing would repeat forever. */
static bool
did_last_move_fail(
    const struct display_arrangement_keeper *keeper,
    const struct compositor_output_list     *outputs
)
{
    if (!compositor_output_list_equal(keeper->outputs_before_last_move, outputs)) {
        return false;
    }

    g_message("The compositor did not move the monitors to their locked places; not trying again");

    return true;
}

static void
move_outputs(
    struct display_arrangement_keeper   *keeper,
    const struct compositor_output_list *outputs,
    const char                          *commands
)
{
    if (did_last_move_fail(keeper, outputs)) {
        return;
    }

    compositor_output_list_destroy(keeper->outputs_before_last_move);

    keeper->outputs_before_last_move = compositor_output_list_copy(outputs);

    compositor_output_follower_run_commands(keeper->follower, commands);
}

/* The saved file is read each time, so arrangements locked in the editor apply without telling this program. */
static void
restore_locked_arrangement(
    struct display_arrangement_keeper   *keeper,
    const struct compositor_output_list *outputs
)
{
    if (outputs == NULL) {
        return;
    }

    if (!keeper->settings->restores_locked_arrangements) {
        return;
    }

    g_autofree char *commands = build_restoring_commands(keeper, outputs);

    if (commands != NULL) {
        move_outputs(keeper, outputs, commands);
    }
}

static void
handle_outputs_changed(
    void                                *user_data,
    const struct compositor_output_list *outputs
)
{
    restore_locked_arrangement(user_data, outputs);
}

static void
handle_configuration_reloaded(
    void *user_data
)
{
    struct display_arrangement_keeper *keeper = user_data;

    replaced_executable_restart_if_replaced(keeper->options->executable_restart);
    display_arrangement_settings_destroy(keeper->settings);

    keeper->settings = display_arrangement_settings_load(keeper->options->configuration_override_path);

    g_clear_pointer(&keeper->outputs_before_last_move, compositor_output_list_destroy);
    restore_locked_arrangement(keeper, compositor_output_follower_get_outputs(keeper->follower));
}

static void
handle_connection_lost(
    void *user_data
)
{
    struct display_arrangement_keeper *keeper = user_data;

    g_main_loop_quit(keeper->main_loop);
}

static const struct compositor_output_follower_handler follower_handler = {
    .handle_outputs_changed        = handle_outputs_changed,
    .handle_configuration_reloaded = handle_configuration_reloaded,
    .handle_connection_lost        = handle_connection_lost,
};

static bool
connect_to_compositor(
    struct display_arrangement_keeper *keeper
)
{
    g_autoptr(GError) error = NULL;

    keeper->follower = compositor_output_follower_connect(
        keeper->options->compositor_socket_path,
        &follower_handler,
        keeper,
        &error
    );

    if (keeper->follower == NULL) {
        g_printerr("Cannot reach the compositor: %s\n", error->message);
        return false;
    }

    return true;
}

static void
release_keeper(
    struct display_arrangement_keeper *keeper
)
{
    compositor_output_follower_destroy(keeper->follower);
    compositor_output_list_destroy(keeper->outputs_before_last_move);
    display_arrangement_settings_destroy(keeper->settings);
    g_main_loop_unref(keeper->main_loop);
}

bool
display_arrangement_keeper_application_run(
    const struct display_arrangement_keeper_options *options
)
{
    struct display_arrangement_keeper keeper = {
        .options   = options,
        .main_loop = g_main_loop_new(NULL, FALSE),
        .settings  = display_arrangement_settings_load(options->configuration_override_path),
    };

    bool is_connected = connect_to_compositor(&keeper);

    if (is_connected) {
        g_main_loop_run(keeper.main_loop);
    }

    release_keeper(&keeper);

    return is_connected;
}
