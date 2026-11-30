#include <locale.h>
#include <stdlib.h>

#include <glib.h>

#include "network-connection-chooser-application.h"
#include "program-command-line.h"
#include "shared-style-sheets.h"
#include "single-instance-lock.h"
#include "software-rendering-preference.h"

static int
run_chooser_program(
    const struct program_command_line_options *command_line
)
{
    const char *compositor_socket_path = g_getenv("SWAYSOCK");

    if (compositor_socket_path == NULL) {
        g_printerr("SWAYSOCK is not set; start the program from the compositor or its bar\n");
        return EXIT_FAILURE;
    }

    const struct network_connection_chooser_options options = {
        .compositor_socket_path      = compositor_socket_path,
        .data_directory              = shared_style_sheets_resolve_data_directory(INSTALLED_DATA_DIRECTORY),
        .configuration_override_path = command_line->configuration_override_path,
        .style_sheet_override_path   = command_line->style_sheet_override_path,
    };

    return network_connection_chooser_application_run(&options) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* A second click while the chooser is open lands on the chooser itself; a second copy from elsewhere leaves quietly. */
static int
run_unless_already_open(
    const struct program_command_line_options *command_line
)
{
    struct single_instance_lock *lock = single_instance_lock_acquire("desktop-shell-network-connection-chooser");

    if (lock == NULL) {
        return EXIT_SUCCESS;
    }

    int exit_status = run_chooser_program(command_line);

    single_instance_lock_release(lock);

    return exit_status;
}

/* Names are sorted for the current locale. */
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

    if (!program_command_line_parse(&argument_count, &arguments, "- choose a network, opened from the bar", &command_line)) {
        return EXIT_FAILURE;
    }

    int exit_status = run_unless_already_open(&command_line);

    program_command_line_options_clear(&command_line);

    return exit_status;
}
