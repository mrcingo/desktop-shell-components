#ifndef NETWORK_MANAGER_WIRELESS_DEVICE_H
#define NETWORK_MANAGER_WIRELESS_DEVICE_H

#include <stdbool.h>
#include <stdint.h>

#include <gio/gio.h>

#include "wifi-list.h"

/** The machine's first Wi-Fi device as NetworkManager reports it.
 *
 * Whether Wi-Fi is turned on, the device's state, the access point in use
 * and every access point the last scan found.
 */

struct network_wireless_device_reading {
    bool service_is_running;
    bool wireless_enabled;
    bool wireless_hardware_enabled; // false when a hardware switch or rfkill blocks Wi-Fi

    char    *device_path; // NULL without Wi-Fi hardware
    uint32_t device_state;
    char    *active_access_point_path; // NULL when not associated

    /** struct wireless_access_point_reading; each owns its object_path and ssid. */
    GArray *access_points;
};

/** Replaces reading with a fresh one.
 *
 * Never fails; a missing service or device reads as absent.
 *
 * \param connection the system bus
 * \param reading    the reading to replace; start from {0}, free with
 *                   network_wireless_device_reading_clear()
 */
void network_wireless_device_read(GDBusConnection *connection, struct network_wireless_device_reading *reading);

/** Frees what reading holds; the struct itself stays the caller's. */
void network_wireless_device_reading_clear(struct network_wireless_device_reading *reading);

/** Returns whether device_state lies between "preparing" and "activated" (NMDeviceState 40 to 90, secrets included). */
bool network_wireless_device_state_is_connecting(uint32_t device_state);

/** Reads one access point's GetAll reply.
 *
 * \param object_path the access point's D-Bus object path
 * \param properties  the GetAll reply
 * \param reading     set to the access point; it owns its strings
 * \return false when the access point's name is missing
 */
bool network_wireless_access_point_from_properties(
    const char                           *object_path,
    GVariant                             *properties,
    struct wireless_access_point_reading *reading
);

#endif
