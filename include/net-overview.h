#ifndef NETWORK_MANAGER_CONNECTION_OVERVIEW_H
#define NETWORK_MANAGER_CONNECTION_OVERVIEW_H

#include <stdbool.h>

#include <gio/gio.h>

#include "net-profiles.h"
#include "wifi-device.h"
#include "wifi-list.h"

/** Everything a network chooser shows, kept current.
 *
 * Wi-Fi on or off, the networks in reach with their saved connections, and
 * every saved connection with whether it is in use. NetworkManager's
 * signals cause a new reading; several in a row, as during a scan, cause
 * one. Saved connections are read again only when they change.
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
    /** A new reading was made. Must not destroy the watch. */
    void (*handle_overview_changed)(void *user_data, const struct network_connection_overview *overview);
};

struct network_connection_overview_watch;

/** Starts watching NetworkManager.
 *
 * Reads at once; the handler is called for later changes only.
 *
 * \param connection the system bus; the watch keeps a reference
 * \param handler    the callbacks; not copied, must outlive the watch
 * \param user_data  passed to every callback
 * \return the watch; free it with network_connection_overview_watch_destroy()
 */
struct network_connection_overview_watch *network_connection_overview_watch_create(
    GDBusConnection                                  *connection,
    const struct network_connection_overview_handler *handler,
    void                                             *user_data
);

/** Frees watch. NULL is ignored. */
void network_connection_overview_watch_destroy(struct network_connection_overview_watch *watch);

/** Returns the latest reading, valid until the next change is reported. */
const struct network_connection_overview *
network_connection_overview_watch_get(const struct network_connection_overview_watch *watch);

/** Builds an overview from readings, as the watch does; for previews and tests.
 *
 * \param overview       receives the overview; zeroed or holding an earlier
 *                       one, which is cleared first
 * \param device_reading the Wi-Fi device's reading
 * \param profiles       the saved profiles; the overview keeps a reference
 */
void network_connection_overview_build(
    struct network_connection_overview           *overview,
    const struct network_wireless_device_reading *device_reading,
    GPtrArray                                    *profiles
);

/** Frees what overview holds and zeroes it. */
void network_connection_overview_clear(struct network_connection_overview *overview);

#endif
