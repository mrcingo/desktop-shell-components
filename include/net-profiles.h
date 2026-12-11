#ifndef NETWORK_MANAGER_CONNECTION_PROFILES_H
#define NETWORK_MANAGER_CONNECTION_PROFILES_H

#include <stdbool.h>
#include <stdint.h>

#include <gio/gio.h>

/** The connections saved in NetworkManager and which of them are in use.
 *
 * Wi-Fi networks joined before, wired settings and VPNs. Values come from
 * another process and are read through typed lookups: anything missing or
 * of another type reads as absent.
 */

enum network_profile_kind {
    NETWORK_PROFILE_KIND_OTHER, // loopback, bridges, mobile broadband, ...
    NETWORK_PROFILE_KIND_WIRELESS,
    NETWORK_PROFILE_KIND_WIRED,
    NETWORK_PROFILE_KIND_VIRTUAL_PRIVATE_NETWORK, // VPN plugins and WireGuard
};

enum network_profile_activity {
    NETWORK_PROFILE_INACTIVE,
    NETWORK_PROFILE_ACTIVATING,
    NETWORK_PROFILE_ACTIVE,
    NETWORK_PROFILE_DEACTIVATING,
};

struct network_connection_profile {
    char                     *settings_path;
    char                     *name; // never NULL
    enum network_profile_kind kind;
    GBytes                   *ssid; // Wi-Fi only, else NULL

    char                         *active_connection_path; // NULL while inactive
    enum network_profile_activity activity;
};

/** Returns the kind for NetworkManager's connection type, such as "802-11-wireless". */
enum network_profile_kind network_profile_kind_from_type(const char *connection_type);

/** Returns the activity for NetworkManager's NMActiveConnectionState number. */
enum network_profile_activity network_profile_activity_from_state(uint32_t active_connection_state);

/** Reads a profile from GetSettings' a{sa{sv}}.
 *
 * \param settings_path the profile's settings object path
 * \param settings      the reply of GetSettings
 * \return the profile, or NULL when settings is not one; free it with
 *         network_connection_profile_free()
 */
struct network_connection_profile *network_connection_profile_from_settings(const char *settings_path, GVariant *settings);

/** Makes a deep copy.
 *
 * \param profile the profile to copy
 * \return the copy; free it with network_connection_profile_free()
 */
struct network_connection_profile *network_connection_profile_copy(const struct network_connection_profile *profile);

/** Frees profile. NULL is ignored. */
void network_connection_profile_free(struct network_connection_profile *profile);

/** Reads every saved profile.
 *
 * \param connection the system bus
 * \return the profiles in NetworkManager's order, empty without the
 *         service; the array frees its elements
 */
GPtrArray *network_connection_profiles_read(GDBusConnection *connection);

/** Fills in the activity of each profile from the connections in use now.
 *
 * Profiles not in use become inactive.
 *
 * \param connection the system bus
 * \param profiles   the profiles to update
 */
void network_connection_profiles_read_activity(GDBusConnection *connection, GPtrArray *profiles);

/** Sets one profile's activity.
 *
 * The paths are NetworkManager's, "/" meaning none.
 *
 * \param profiles                the profiles to look in
 * \param settings_path           the settings path of the profile to update
 * \param active_connection_path  the profile's active connection
 * \param active_connection_state NetworkManager's NMActiveConnectionState number
 */
void network_connection_profiles_mark_active(
    GPtrArray  *profiles,
    const char *settings_path,
    const char *active_connection_path,
    uint32_t    active_connection_state
);

#endif
