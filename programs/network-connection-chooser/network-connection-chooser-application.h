#ifndef NETWORK_CONNECTION_CHOOSER_APPLICATION_H
#define NETWORK_CONNECTION_CHOOSER_APPLICATION_H

#include <stdbool.h>

/*
 * Shows the network chooser below the bar where it was clicked, and lives
 * only as long as it is open: clicking elsewhere, Escape or opening the
 * settings ends the program.
 */

struct network_connection_chooser_options {
    const char *compositor_socket_path;
    const char *data_directory;
    const char *configuration_override_path; // NULL for the usual places
    const char *style_sheet_override_path;   // NULL for the shipped one
};

/* Returns false if it could not start. */
bool network_connection_chooser_application_run(const struct network_connection_chooser_options *options);

#endif
