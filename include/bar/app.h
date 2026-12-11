#ifndef WORKSPACE_WINDOW_BAR_APPLICATION_H
#define WORKSPACE_WINDOW_BAR_APPLICATION_H

#include <stdbool.h>

#include "restart.h"

/** A workspace window bar on every monitor, kept current from the compositor. */
struct workspace_window_bar_options {
    const char *compositor_socket_path;
    const char *data_directory;
    const char *configuration_override_path; // NULL for the usual places
    const char *style_sheet_override_path;   // NULL for the shipped one

    const struct replaced_executable_restart *executable_restart; // used on configuration reloads
};

/** Runs the bars until the compositor exits or the bar is turned off.
 *
 * \param options where to find the compositor, data and settings
 * \return false if the bar could not start
 */
bool workspace_window_bar_application_run(const struct workspace_window_bar_options *options);

#endif
