#ifndef NETWORK_MANAGER_CONNECTION_PROFILES_H
#define NETWORK_MANAGER_CONNECTION_PROFILES_H

#include <stdbool.h>
#include <stdint.h>

#include <gio/gio.h>

/*
 * The connections saved in NetworkManager (Wi-Fi networks joined before,
 * wired settings, VPNs) and which of them are in use. Values come from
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

enum network_profile_kind network_profile_kind_from_type(const char *connection_type);

/* NetworkManager's NMActiveConnectionState number. */
enum network_profile_activity network_profile_activity_from_state(uint32_t active_connection_state);

/* A profile from GetSettings' a{sa{sv}}, or NULL when settings is not one. Free with network_connection_profile_free(). */
struct network_connection_profile *network_connection_profile_from_settings(const char *settings_path, GVariant *settings);

/* A deep copy. Free it with network_connection_profile_free(). */
struct network_connection_profile *network_connection_profile_copy(const struct network_connection_profile *profile);

void network_connection_profile_free(struct network_connection_profile *profile);

/* Every saved profile, in NetworkManager's order; empty without the service. Frees its elements. */
GPtrArray *network_connection_profiles_read(GDBusConnection *connection);

/* Fills in the activity of each profile from the connections in use now; profiles not in use become inactive. */
void network_connection_profiles_read_activity(GDBusConnection *connection, GPtrArray *profiles);

/* Sets one profile's activity; the paths are NetworkManager's, "/" meaning none. */
void network_connection_profiles_mark_active(
    GPtrArray  *profiles,
    const char *settings_path,
    const char *active_connection_path,
    uint32_t    active_connection_state
);

#endif
