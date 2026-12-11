#ifndef WIRELESS_PROFILE_SETTINGS_H
#define WIRELESS_PROFILE_SETTINGS_H

#include <stdbool.h>

#include <gio/gio.h>

#include "wifi-list.h"

/** NetworkManager connection settings (a{sa{sv}}) for joining a Wi-Fi network.
 *
 * Also for giving a saved one a new password. The password strings these
 * values hold are wiped when the values are freed; copies made while sending
 * them over D-Bus are not in this program's hands.
 */

struct wireless_profile_details {
    GBytes                        *ssid;
    const char                    *name; // shown in connection lists
    enum wireless_network_security security;
    const char                    *password; // NULL for networks without one
    bool                           connects_automatically;
};

/** Builds the settings for joining a network.
 *
 * Profiles are saved for every user of the machine, as Windows does.
 *
 * \param details the network and how to join it
 * \return a floating a{sa{sv}}
 */
GVariant *wireless_profile_settings_build(const struct wireless_profile_details *details);

/** Copies saved settings with the password replaced.
 *
 * \param settings GetSettings' a{sa{sv}}
 * \param password the new password
 * \return a floating copy, or NULL when settings is not an a{sa{sv}}
 */
GVariant *wireless_profile_settings_replace_password(GVariant *settings, const char *password);

#endif
