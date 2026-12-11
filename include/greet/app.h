#ifndef LOGIN_GREETER_APPLICATION_H
#define LOGIN_GREETER_APPLICATION_H

#include <stdbool.h>

#include <glib.h>

/** The login screen.
 *
 * One full-screen layer surface per monitor, with the login form on the
 * monitor the pointer last entered.
 */

struct login_greeter_options {
    const char *login_daemon_socket_path;
    const char *data_directory;

    const char *configuration_override_path; // NULL for the usual places
    const char *style_sheet_override_path;   // NULL for the shipped one
    GPtrArray  *session_entries;             // struct desktop_session_entry, not empty
};

/** Runs the login screen.
 *
 * \param options the sockets, paths and sessions to offer
 * \return true once a session has been started, false when the greeter
 *         cannot continue
 */
bool login_greeter_application_run(const struct login_greeter_options *options);

#endif
