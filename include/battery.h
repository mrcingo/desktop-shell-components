#ifndef BATTERY_CHARGE_STATUS_H
#define BATTERY_CHARGE_STATUS_H

#include <stdbool.h>
#include <stdint.h>

#include <gio/gio.h>

/** The battery as UPower sums it up for display.
 *
 * UPower's "DisplayDevice" combines every battery of the machine. Its
 * charge, whether it is charging and the time left are read.
 */
enum battery_charge_state {
    BATTERY_CHARGE_STATE_UNKNOWN,
    BATTERY_CHARGE_STATE_CHARGING,
    BATTERY_CHARGE_STATE_DISCHARGING,
    BATTERY_CHARGE_STATE_EMPTY,
    BATTERY_CHARGE_STATE_FULLY_CHARGED,
    BATTERY_CHARGE_STATE_PENDING_CHARGE,
    BATTERY_CHARGE_STATE_PENDING_DISCHARGE,
};

struct battery_charge_status {
    bool                      is_present; // false without a battery or without UPower
    int                       percent;    // 0 to 100
    enum battery_charge_state state;
    int64_t                   seconds_until_empty; // 0 when unknown
    int64_t                   seconds_until_full;  // 0 when unknown
};

/** The UPower object path whose signals change the status. */
extern const char battery_charge_status_object_path[];

/** Reads the status from UPower.
 *
 * \param connection the system bus
 * \param status     receives the status; is_present is false without UPower
 */
void battery_charge_status_read(GDBusConnection *connection, struct battery_charge_status *status);

/** Reads org.freedesktop.UPower.Device properties.
 *
 * \param device_properties an a{sv} of the device's properties, or NULL
 * \param status            receives the status
 */
void battery_charge_status_parse(GVariant *device_properties, struct battery_charge_status *status);

#endif
