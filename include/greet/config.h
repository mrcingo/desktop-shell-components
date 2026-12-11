#ifndef LOGIN_GREETER_SETTINGS_H
#define LOGIN_GREETER_SETTINGS_H

#include <stdbool.h>

/** Settings from greet.ini.
 *
 * The login screen reads them from /etc/xdg/ds. Every one is optional.
 */

struct login_greeter_settings {
    char *prefilled_username;             // NULL to start with an empty field
    char *default_session_name;           // NULL for the first session
    bool  follows_system_keyboard_layout; // the layout set with localectl
};

/** Loads the settings.
 *
 * \param override_path the --config file, or NULL
 * \return the settings; free them with login_greeter_settings_destroy()
 */
struct login_greeter_settings *login_greeter_settings_load(const char *override_path);

/** Frees settings. NULL is ignored. */
void login_greeter_settings_destroy(struct login_greeter_settings *settings);

#endif
