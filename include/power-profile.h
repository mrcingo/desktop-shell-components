#ifndef POWER_PROFILE_STATUS_H
#define POWER_PROFILE_STATUS_H

#include <gio/gio.h>

/** The power profile chosen through power-profiles-daemon on D-Bus.
 *
 * Profiles are power-saver, balanced and performance; also switches to the
 * next one.
 */

struct power_profile_status {
    char  *active_profile;     // NULL when the service is not running
    char **available_profiles; // NULL-terminated, in the service's order; NULL when unknown
};

/** Reads the status from the service, replacing what status held. */
void power_profile_status_read(GDBusConnection *connection, struct power_profile_status *status);

/** Frees the fields of status and empties it. */
void power_profile_status_clear(struct power_profile_status *status);

/** Finds the profile to switch to.
 *
 * The order is power-saver, balanced, performance, wrapping around and
 * skipping profiles the machine lacks.
 *
 * \param current_profile    the active profile
 * \param available_profiles the machine's profiles, NULL-terminated
 * \return the profile after current_profile, or NULL when there is nothing to switch to
 */
const char *power_profile_following(const char *current_profile, const char *const *available_profiles);

/** Asks the service to switch profiles.
 *
 * It may refuse, which is logged.
 *
 * \param connection the system bus
 * \param profile    the profile to switch to
 */
void power_profile_activate(GDBusConnection *connection, const char *profile);

#endif
