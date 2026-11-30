#include <locale.h>
#include <stdlib.h>

#include <glib.h>

#include "display-arrangement-keeper-application.h"
#include "program-command-line.h"
#include "replaced-executable-restart.h"
#include "saved-display-arrangements.h"
#include "single-instance-lock.h"

static int
run_display_arrangement_keeper(
    const struct program_command_line_options *command_line,
    const struct replaced_executable_restart  *executable_restart
)
{
    const char *compositor_socket_path = g_getenv("SWAYSOCK");

    g_autofree char *saved_arrangements_path = saved_display_arrangements_default_path();

    if (compositor_socket_path == NULL) {
        g_printerr("SWAYSOCK is not set; start the program from the compositor's configuration\n");
        return EXIT_FAILURE;
    }

    const struct display_arrangement_keeper_options options = {
        .compositor_socket_path      = compositor_socket_path,
        .configuration_override_path = command_line->configuration_override_path,
        .saved_arrangements_path     = saved_arrangements_path,
        .executable_restart          = executable_restart,
    };

    return display_arrangement_keeper_application_run(&options) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* The compositor starts the program on every configuration reload; extra copies leave quietly. */
static int
run_unless_already_running(
    const struct program_command_line_options *command_line,
    const struct replaced_executable_restart  *executable_restart
)
{
    struct single_instance_lock *lock = single_instance_lock_acquire("desktop-shell-display-arrangement-keeper");

    if (lock == NULL) {
        return EXIT_SUCCESS;
    }

    int exit_status = run_display_arrangement_keeper(command_line, executable_restart);

    single_instance_lock_release(lock);

    return exit_status;
}

static int
parse_command_line_and_run(
    int                                       argument_count,
    char                                     *arguments[],
    const struct replaced_executable_restart *executable_restart
)
{
    struct program_command_line_options command_line = {0};

    setlocale(LC_ALL, "");

    if (!program_command_line_parse(
            &argument_count,
            &arguments,
            "- put monitors back where they were locked in the display arrangement editor",
            &command_line
        )) {
        return EXIT_FAILURE;
    }

    int exit_status = run_unless_already_running(&command_line, executable_restart);

    program_command_line_options_clear(&command_line);

    return exit_status;
}

/* The original command line is kept for restarting after an upgrade, before parsing changes it. */
int
main(
    int   argument_count,
    char *arguments[]
)
{
    struct replaced_executable_restart *executable_restart = replaced_executable_restart_create(argument_count, arguments);
    int                                 exit_status = parse_command_line_and_run(argument_count, arguments, executable_restart);

    replaced_executable_restart_destroy(executable_restart);

    return exit_status;
}
