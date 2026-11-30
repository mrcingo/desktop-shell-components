#ifndef NETWORK_MANAGER_CONNECTION_OVERVIEW_H
#define NETWORK_MANAGER_CONNECTION_OVERVIEW_H

#include <stdbool.h>

#include <gio/gio.h>

#include "network-manager-connection-profiles.h"
#include "network-manager-wireless-device.h"
#include "wireless-network-list.h"

/*
 * Everything a network chooser shows, kept current: Wi-Fi on or off, the
 * networks in reach with their saved connections, and every saved
 * connection with whether it is in use. NetworkManager's signals cause a
 * new reading; several in a row, as during a scan, cause one. Saved
 * connections are read again only when they change.
 */

struct network_connection_overview {
    bool service_is_running;
    bool wireless_enabled;
    bool wireless_hardware_enabled;
    bool wireless_is_connecting;

    char      *wireless_device_path; // NULL without Wi-Fi hardware
    GPtrArray *wireless_networks;    // struct wireless_network, in the order to show
    GPtrArray *profiles;             // struct network_connection_profile, every saved one
};

struct network_connection_overview_handler {
    /* After a new reading. Must not destroy the watch. */
    void (*handle_overview_changed)(void *user_data, const struct network_connection_overview *overview);
};

struct network_connection_overview_watch;

/* Reads at once; the handler is called for later changes only. */
struct network_connection_overview_watch *network_connection_overview_watch_create(
    GDBusConnection                                  *connection,
    const struct network_connection_overview_handler *handler,
    void                                             *user_data
);

void network_connection_overview_watch_destroy(struct network_connection_overview_watch *watch);

/* Valid until the next change is reported. */
const struct network_connection_overview *
network_connection_overview_watch_get(const struct network_connection_overview_watch *watch);

/* Builds an overview from readings, as the watch does; for previews and tests. Keeps a reference to profiles. */
void network_connection_overview_build(
    struct network_connection_overview           *overview,
    const struct network_wireless_device_reading *device_reading,
    GPtrArray                                    *profiles
);

void network_connection_overview_clear(struct network_connection_overview *overview);

#endif
