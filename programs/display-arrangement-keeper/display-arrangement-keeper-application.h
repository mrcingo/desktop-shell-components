#ifndef DISPLAY_ARRANGEMENT_KEEPER_APPLICATION_H
#define DISPLAY_ARRANGEMENT_KEEPER_APPLICATION_H

#include <stdbool.h>

#include "replaced-executable-restart.h"

struct display_arrangement_keeper_options {
    const char                               *compositor_socket_path;
    const char                               *configuration_override_path; // NULL unless --config was given
    const char                               *saved_arrangements_path;
    const struct replaced_executable_restart *executable_restart;
};

/* Puts monitors back where they were locked until the compositor goes away. False if it cannot be reached. */
bool display_arrangement_keeper_application_run(const struct display_arrangement_keeper_options *options);

#endif
