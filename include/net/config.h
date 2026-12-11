#ifndef NETWORK_CONNECTION_CHOOSER_SETTINGS_H
#define NETWORK_CONNECTION_CHOOSER_SETTINGS_H

#include <stdbool.h>

/** Settings from net.ini.
 *
 * Every one is optional; see net.ini in the shipped examples for the
 * defaults.
 */

struct network_connection_chooser_settings {
    int   panel_width; // pixels
    bool  scans_on_open;
    char *settings_command; // run without a shell; empty for no settings button action
    bool  follows_sway_bar;
};

/** Loads the settings.
 *
 * \param override_path the --config file, or NULL
 * \return the settings; free them with network_connection_chooser_settings_destroy()
 */
struct network_connection_chooser_settings *network_connection_chooser_settings_load(const char *override_path);

/** Frees settings. NULL is ignored. */
void network_connection_chooser_settings_destroy(struct network_connection_chooser_settings *settings);

#endif
