#ifndef NETWORK_CONNECTION_CHOOSER_SETTINGS_H
#define NETWORK_CONNECTION_CHOOSER_SETTINGS_H

#include <stdbool.h>

/*
 * Settings from network-connection-chooser.ini. Every one is optional; see
 * network-connection-chooser.ini in the shipped examples for the defaults.
 */

struct network_connection_chooser_settings {
    int   panel_width; // pixels
    bool  scans_on_open;
    char *settings_command; // run without a shell; empty for no settings button action
    bool  follows_sway_bar;
};

/* override_path is the --config file, or NULL. */
struct network_connection_chooser_settings *network_connection_chooser_settings_load(const char *override_path);

void network_connection_chooser_settings_destroy(struct network_connection_chooser_settings *settings);

#endif
