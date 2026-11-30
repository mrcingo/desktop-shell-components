#include <locale.h>
#include <stdlib.h>

#include <glib.h>

#include "display-arrangement-editor-application.h"
#include "program-command-line.h"
#include "saved-display-arrangements.h"
#include "shared-style-sheets.h"
#include "single-instance-lock.h"
#include "software-rendering-preference.h"

static int
run_display_arrangement_editor(
    const char                                *compositor_socket_path,
    const struct program_command_line_options *command_line
)
{
    g_autofree char *saved_arrangements_path = saved_display_arrangements_default_path();

    const struct display_arrangement_editor_options options = {
        .compositor_socket_path      = compositor_socket_path,
        .data_directory              = shared_style_sheets_resolve_data_directory(INSTALLED_DATA_DIRECTORY),
        .configuration_override_path = command_line->configuration_override_path,
        .style_sheet_override_path   = command_line->style_sheet_override_path,
        .saved_arrangements_path     = saved_arrangements_path,
    };

    return display_arrangement_editor_application_run(&options) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* A second click on the bar brings the open editor to the front instead of opening another. */
static int
run_or_focus_with_compositor(
    const char                                *compositor_socket_path,
    const struct program_command_line_options *command_line
)
{
    struct single_instance_lock *lock = single_instance_lock_acquire("desktop-shell-display-arrangement-editor");

    if (lock == NULL) {
        display_arrangement_editor_application_focus_open_window(compositor_socket_path);
        return EXIT_SUCCESS;
    }

    int exit_status = run_display_arrangement_editor(compositor_socket_path, command_line);

    single_instance_lock_release(lock);

    return exit_status;
}

static int
run_or_focus_open_window(
    const struct program_command_line_options *command_line
)
{
    const char *compositor_socket_path = g_getenv("SWAYSOCK");

    if (compositor_socket_path == NULL) {
        g_printerr("SWAYSOCK is not set; start the program from within sway\n");
        return EXIT_FAILURE;
    }

    return run_or_focus_with_compositor(compositor_socket_path, command_line);
}

static void
prepare_process_environment(void)
{
    setlocale(LC_ALL, "");
    prefer_software_rendering_for_simple_interface();
}

int
main(
    int   argument_count,
    char *arguments[]
)
{
    struct program_command_line_options command_line = {0};

    prepare_process_environment();

    if (!program_command_line_parse(
            &argument_count,
            &arguments,
            "- drag monitors into place and lock the arrangement",
            &command_line
        )) {
        return EXIT_FAILURE;
    }

    int exit_status = run_or_focus_open_window(&command_line);

    program_command_line_options_clear(&command_line);

    return exit_status;
}
