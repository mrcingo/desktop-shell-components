#ifndef NETWORK_MANAGER_WIRELESS_DEVICE_H
#define NETWORK_MANAGER_WIRELESS_DEVICE_H

#include <stdbool.h>
#include <stdint.h>

#include <gio/gio.h>

#include "wireless-network-list.h"

/*
 * The machine's first Wi-Fi device as NetworkManager reports it: whether
 * Wi-Fi is turned on, the device's state, the access point in use and every
 * access point the last scan found.
 */

struct network_wireless_device_reading {
    bool service_is_running;
    bool wireless_enabled;
    bool wireless_hardware_enabled; // false when a hardware switch or rfkill blocks Wi-Fi

    char    *device_path; // NULL without Wi-Fi hardware
    uint32_t device_state;
    char    *active_access_point_path; // NULL when not associated

    /* struct wireless_access_point_reading; each owns its object_path and ssid. */
    GArray *access_points;
};

/* Replaces reading with a fresh one; never fails, a missing service or device reads as absent. Start from {0}. */
void network_wireless_device_read(GDBusConnection *connection, struct network_wireless_device_reading *reading);

void network_wireless_device_reading_clear(struct network_wireless_device_reading *reading);

/* Between "preparing" and "activated" (NMDeviceState 40 to 90, secrets included). */
bool network_wireless_device_state_is_connecting(uint32_t device_state);

/* Reads one access point's GetAll reply; false when its name is missing. The reading owns its strings. */
bool network_wireless_access_point_from_properties(
    const char                           *object_path,
    GVariant                             *properties,
    struct wireless_access_point_reading *reading
);

#endif
