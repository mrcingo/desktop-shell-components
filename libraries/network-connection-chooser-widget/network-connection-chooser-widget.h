#ifndef NETWORK_CONNECTION_CHOOSER_WIDGET_H
#define NETWORK_CONNECTION_CHOOSER_WIDGET_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "network-manager-connection-overview.h"
#include "network-manager-connection-requests.h"

/*
 * The panel for choosing a network, like the Wi-Fi flyout of Windows 11:
 * Wi-Fi on or off, the networks in reach (activate one to open it and
 * connect, disconnect or forget), saved wired and VPN connections, a scan
 * button and a way to the full settings. It shows what it is given and
 * reports what the person asks for; it never talks to a service itself.
 */

struct network_connection_chooser_handler {
    void (*handle_wireless_switched)(void *user_data, bool is_enabled);
    /* password is NULL when none was asked for; copy it during the call if needed. */
    void (*handle_wireless_connect)(
        void                          *user_data,
        const struct wireless_network *network,
        const char                    *password,
        bool                           connects_automatically
    );
    void (*handle_wireless_disconnect)(void *user_data, const struct wireless_network *network);
    void (*handle_wireless_forget)(void *user_data, const struct wireless_network *network);
    /* A wired or VPN connection was activated: connect it, or disconnect it when in use. */
    void (*handle_profile_toggle)(void *user_data, const struct network_connection_profile *profile);
    void (*handle_scan)(void *user_data);
    void (*handle_open_settings)(void *user_data);
};

struct network_connection_chooser;

/* Callbacks must not destroy the chooser. */
struct network_connection_chooser *
network_connection_chooser_create(int width, const struct network_connection_chooser_handler *handler, void *user_data);

void network_connection_chooser_destroy(struct network_connection_chooser *chooser);

GtkWidget *network_connection_chooser_get_widget(struct network_connection_chooser *chooser);

/* Shows a new reading; rows are updated in place, so an open row and its typed password stay. */
void network_connection_chooser_show_overview(
    struct network_connection_chooser        *chooser,
    const struct network_connection_overview *overview
);

/*
 * The key an attempt for a network or a saved connection is reported with:
 * the network name in hexadecimal, or the connection's settings path.
 * Free with g_free().
 */
char *network_connection_chooser_wireless_attempt_key(const struct wireless_network *network);
char *network_connection_chooser_profile_attempt_key(const struct network_connection_profile *profile);

void network_connection_chooser_report_attempt(
    struct network_connection_chooser      *chooser,
    const char                             *attempt_key,
    enum network_connection_attempt_outcome outcome,
    const char                             *message
);

/* A line at the bottom, such as a refused request; "" hides it. */
void network_connection_chooser_report_problem(struct network_connection_chooser *chooser, const char *message);

/* Gives the keyboard to the list, so arrow keys and Enter work at once. */
void network_connection_chooser_focus(struct network_connection_chooser *chooser);

#endif
