#include <gtk/gtk.h>

#include "compositor-ipc-client.h"
#include "compositor-matched-appearance.h"
#include "compositor-output-follower.h"
#include "compositor-output-position-commands.h"
#include "display-arrangement-editor-application.h"
#include "display-arrangement-editor-window.h"
#include "display-arrangement-geometry.h"
#include "display-arrangement-settings.h"
#include "saved-display-arrangements.h"

/* The window's application identifier: GTK takes it from the program name. */
static const char focus_open_window_command[] = "[app_id=\"^desktop-shell-display-arrangement-editor$\"] focus";

struct display_arrangement_editor {
    const struct display_arrangement_editor_options *options;
    GtkApplication                                  *gtk_application;
    struct display_arrangement_settings             *settings;
    struct compositor_output_follower               *follower;
    struct compositor_ipc_client                    *appearance_client; // only for reading the bar's look
    struct compositor_matched_appearance            *appearance;
    struct display_arrangement_editor_window        *window;
};

static const struct compositor_output_list *
current_outputs(
    const struct display_arrangement_editor *editor
)
{
    return compositor_output_follower_get_outputs(editor->follower);
}

static bool
save_remembered_arrangement(
    const struct display_arrangement_editor *editor,
    const struct compositor_output_list     *arrangement,
    GError                                 **error
)
{
    struct saved_display_arrangements *arrangements = saved_display_arrangements_load(editor->options->saved_arrangements_path);

    saved_display_arrangements_remember(arrangements, arrangement);

    bool is_saved = saved_display_arrangements_save(arrangements, error);

    saved_display_arrangements_destroy(arrangements);

    return is_saved;
}

/* Kept like Windows keeps it, so a reload or replugging puts the monitors back here. */
static void
remember_arrangement(
    const struct display_arrangement_editor *editor,
    const struct compositor_output_list     *arrangement
)
{
    g_autoptr(GError) error = NULL;

    if (!save_remembered_arrangement(editor, arrangement, &error)) {
        display_arrangement_editor_window_show_problem(editor->window, error->message);
    }
}

static void
move_outputs_to(
    struct display_arrangement_editor   *editor,
    const struct compositor_output_list *arrangement
)
{
    g_autofree char *commands = compositor_output_position_commands_build(arrangement, current_outputs(editor));

    remember_arrangement(editor, arrangement);

    if (commands != NULL) {
        compositor_output_follower_run_commands(editor->follower, commands);
    }
}

static void
handle_arrangement_changed(
    void                                *user_data,
    const struct compositor_output_list *arrangement
)
{
    struct display_arrangement_editor *editor = user_data;

    if (current_outputs(editor) != NULL) {
        move_outputs_to(editor, arrangement);
    }
}

static struct display_rectangle *
copy_places(
    const struct compositor_output_list *outputs
)
{
    struct display_rectangle *places = g_new0(struct display_rectangle, outputs->count + 1);

    for (size_t i = 0; i < outputs->count; i++) {
        places[i] = (struct display_rectangle){
            outputs->outputs[i].x,
            outputs->outputs[i].y,
            outputs->outputs[i].width,
            outputs->outputs[i].height
        };
    }

    return places;
}

static struct compositor_output_list *
build_side_by_side_arrangement(
    const struct compositor_output_list *outputs
)
{
    struct compositor_output_list *arrangement = compositor_output_list_copy(outputs);

    g_autofree struct display_rectangle *places = copy_places(outputs);

    display_arrangement_place_side_by_side(places, outputs->count);

    for (size_t i = 0; i < outputs->count; i++) {
        arrangement->outputs[i].x = places[i].x;
        arrangement->outputs[i].y = places[i].y;
    }

    return arrangement;
}

static void
handle_side_by_side_requested(
    void *user_data
)
{
    struct display_arrangement_editor *editor = user_data;

    if (current_outputs(editor) == NULL) {
        return;
    }

    struct compositor_output_list *arrangement = build_side_by_side_arrangement(current_outputs(editor));

    move_outputs_to(editor, arrangement);
    compositor_output_list_destroy(arrangement);
}

static bool
is_locked_in_saved_file(
    const struct display_arrangement_editor *editor,
    const struct compositor_output_list     *outputs
)
{
    struct saved_display_arrangements *arrangements = saved_display_arrangements_load(editor->options->saved_arrangements_path);
    bool                               is_locked    = saved_display_arrangements_is_locked(arrangements, outputs);

    saved_display_arrangements_destroy(arrangements);

    return is_locked;
}

static void
change_lock(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs,
    bool                                 is_locking
)
{
    if (is_locking) {
        saved_display_arrangements_lock(arrangements, outputs);
        return;
    }

    saved_display_arrangements_unlock(arrangements, outputs);
}

static bool
save_lock(
    const struct display_arrangement_editor *editor,
    bool                                     is_locking,
    GError                                 **error
)
{
    struct saved_display_arrangements *arrangements = saved_display_arrangements_load(editor->options->saved_arrangements_path);

    change_lock(arrangements, current_outputs(editor), is_locking);

    bool is_saved = saved_display_arrangements_save(arrangements, error);

    saved_display_arrangements_destroy(arrangements);

    return is_saved;
}

static bool
save_lock_or_show_problem(
    const struct display_arrangement_editor *editor,
    bool                                     is_locking
)
{
    g_autoptr(GError) error = NULL;

    if (save_lock(editor, is_locking, &error)) {
        return true;
    }

    display_arrangement_editor_window_show_problem(editor->window, error->message);

    return false;
}

static void
handle_lock_requested(
    void *user_data,
    bool  is_locking
)
{
    struct display_arrangement_editor *editor = user_data;

    if (current_outputs(editor) == NULL) {
        return;
    }

    if (save_lock_or_show_problem(editor, is_locking)) {
        display_arrangement_editor_window_show_locked(editor->window, is_locking);
    }
}

static const struct display_arrangement_editor_window_handler window_handler = {
    .handle_arrangement_changed    = handle_arrangement_changed,
    .handle_side_by_side_requested = handle_side_by_side_requested,
    .handle_lock_requested         = handle_lock_requested,
};

static void
handle_outputs_changed(
    void                                *user_data,
    const struct compositor_output_list *outputs
)
{
    struct display_arrangement_editor *editor = user_data;

    display_arrangement_editor_window_show_outputs(editor->window, outputs);
    display_arrangement_editor_window_show_locked(editor->window, is_locked_in_saved_file(editor, outputs));
}

/* Without its own connection the bar's look cannot be asked for. */
static bool
follows_sway_bar(
    const struct display_arrangement_editor *editor
)
{
    if (editor->appearance_client == NULL) {
        return false;
    }

    return editor->settings->follows_sway_bar;
}

static void
handle_configuration_reloaded(
    void *user_data
)
{
    struct display_arrangement_editor *editor = user_data;

    display_arrangement_settings_destroy(editor->settings);

    editor->settings = display_arrangement_settings_load(editor->options->configuration_override_path);

    compositor_matched_appearance_refresh(editor->appearance, follows_sway_bar(editor));
}

static void
handle_connection_lost(
    void *user_data
)
{
    struct display_arrangement_editor *editor = user_data;

    g_application_quit(G_APPLICATION(editor->gtk_application));
}

static const struct compositor_output_follower_handler follower_handler = {
    .handle_outputs_changed        = handle_outputs_changed,
    .handle_configuration_reloaded = handle_configuration_reloaded,
    .handle_connection_lost        = handle_connection_lost,
};

/* Connections that only send requests; the output follower notices when the compositor leaves. */
static void
ignore_event(
    void     *user_data,
    uint32_t  event_type,
    JsonNode *event_payload
)
{}

static void
ignore_connection_lost(
    void *user_data
)
{}

static const struct compositor_ipc_client_handler request_only_client_handler = {
    .handle_event           = ignore_event,
    .handle_connection_lost = ignore_connection_lost,
};

static void
start_appearance(
    struct display_arrangement_editor *editor
)
{
    const struct display_arrangement_editor_options *options = editor->options;

    editor->appearance_client = compositor_ipc_client_connect(
        options->compositor_socket_path,
        &request_only_client_handler,
        editor,
        NULL
    );
    editor->appearance = compositor_matched_appearance_create(
        gdk_display_get_default(),
        editor->appearance_client,
        options->data_directory,
        "display-arrangement-editor",
        options->style_sheet_override_path
    );

    compositor_matched_appearance_refresh(editor->appearance, follows_sway_bar(editor));
}

static void
handle_activate(
    GtkApplication *gtk_application,
    gpointer        user_data
)
{
    struct display_arrangement_editor *editor = user_data;

    g_autoptr(GError) error = NULL;

    start_appearance(editor);

    editor->window = display_arrangement_editor_window_create(
        gtk_application,
        editor->settings->snap_distance,
        &window_handler,
        editor
    );
    editor->follower = compositor_output_follower_connect(
        editor->options->compositor_socket_path,
        &follower_handler,
        editor,
        &error
    );

    if (editor->follower == NULL) {
        display_arrangement_editor_window_show_problem(editor->window, error->message);
    }
}

static void
release_editor(
    struct display_arrangement_editor *editor
)
{
    compositor_output_follower_destroy(editor->follower);
    display_arrangement_editor_window_destroy(editor->window);
    compositor_matched_appearance_destroy(editor->appearance);
    compositor_ipc_client_destroy(editor->appearance_client);
    display_arrangement_settings_destroy(editor->settings);
    g_object_unref(editor->gtk_application);
}

bool
display_arrangement_editor_application_run(
    const struct display_arrangement_editor_options *options
)
{
    struct display_arrangement_editor editor = {
        .options         = options,
        .gtk_application = gtk_application_new(NULL, G_APPLICATION_NON_UNIQUE),
        .settings        = display_arrangement_settings_load(options->configuration_override_path),
    };

    g_signal_connect(editor.gtk_application, "activate", G_CALLBACK(handle_activate), &editor);
    g_application_run(G_APPLICATION(editor.gtk_application), 0, NULL);

    bool could_follow_outputs = editor.follower != NULL;

    release_editor(&editor);

    return could_follow_outputs;
}

static void
quit_main_loop(
    JsonNode *reply_payload,
    void     *user_data
)
{
    g_main_loop_quit(user_data);
}

void
display_arrangement_editor_application_focus_open_window(
    const char *compositor_socket_path
)
{
    struct compositor_ipc_client
              *client    = compositor_ipc_client_connect(compositor_socket_path, &request_only_client_handler, NULL, NULL);
    GMainLoop *main_loop = g_main_loop_new(NULL, FALSE);

    if (client != NULL) {
        compositor_ipc_client_send_request(
            client,
            COMPOSITOR_IPC_REQUEST_RUN_COMMAND,
            focus_open_window_command,
            quit_main_loop,
            main_loop
        );
        g_main_loop_run(main_loop);
    }

    compositor_ipc_client_destroy(client);
    g_main_loop_unref(main_loop);
}
