#ifndef DISPLAY_ARRANGEMENT_KEEPER_APPLICATION_H
#define DISPLAY_ARRANGEMENT_KEEPER_APPLICATION_H

#include <stdbool.h>

#include "restart.h"

struct display_arrangement_keeper_options {
    const char                               *compositor_socket_path;
    const char                               *configuration_override_path; // NULL unless --config was given
    const char                               *saved_arrangements_path;
    const struct replaced_executable_restart *executable_restart;
};

/** Puts monitors back where they were locked until the compositor goes away.
 *
 * \param options where to find the compositor, settings and saved arrangements
 * \return false if the compositor cannot be reached
 */
bool display_arrangement_keeper_application_run(const struct display_arrangement_keeper_options *options);

#endif
