#ifndef WIRELESS_NETWORK_LIST_H
#define WIRELESS_NETWORK_LIST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <glib.h>

/** The Wi-Fi networks to offer, built from what a scan found.
 *
 * One entry per network name, since access points sharing a name are one
 * network, at the signal of its strongest access point. The network in use
 * comes first, then the others by signal. Names come over the air as any
 * bytes; they are made safe to show.
 */

enum wireless_network_security {
    WIRELESS_NETWORK_SECURITY_OPEN,
    WIRELESS_NETWORK_SECURITY_ENHANCED_OPEN, // encrypted without a password (OWE)
    WIRELESS_NETWORK_SECURITY_PERSONAL,      // a password: WPA, WPA2 or WPA2/WPA3
    WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL, // a password, WPA3 only (SAE)
    WIRELESS_NETWORK_SECURITY_ENTERPRISE,    // a user name and certificates (802.1X)
    WIRELESS_NETWORK_SECURITY_LEGACY,        // WEP, too weak to offer for new connections
};

/** One access point as NetworkManager reports it; the reading keeps ownership. */
struct wireless_access_point_reading {
    const char *object_path;
    GBytes     *ssid; // empty for hidden networks
    unsigned    strength_percent;
    uint32_t    flags;     // NM80211ApFlags
    uint32_t    wpa_flags; // NM80211ApSecurityFlags
    uint32_t    rsn_flags;
};

/** A saved Wi-Fi connection; the caller keeps ownership. */
struct wireless_saved_profile {
    const char *settings_path;
    GBytes     *ssid;
};

struct wireless_network {
    char                          *display_name; // valid UTF-8 without control characters, never NULL
    GBytes                        *ssid;
    char                          *access_point_path; // the strongest access point
    unsigned                       strength_percent;
    enum wireless_network_security security;
    bool                           is_active;          // the device uses one of its access points
    char                          *saved_profile_path; // NULL unless saved
};

/** Tells a network's security from NetworkManager's access point flags.
 *
 * \param flags     NM80211ApFlags
 * \param wpa_flags NM80211ApSecurityFlags of WPA
 * \param rsn_flags NM80211ApSecurityFlags of RSN (WPA2 and WPA3)
 * \return the security
 */
enum wireless_network_security wireless_network_security_from_flags(uint32_t flags, uint32_t wpa_flags, uint32_t rsn_flags);

/** Returns whether the network needs a password typed in before a first connection. */
bool wireless_network_security_asks_for_password(enum wireless_network_security security);

/** Returns whether the network can be joined from a simple form: not enterprise, not WEP. */
bool wireless_network_security_is_supported(enum wireless_network_security security);

/** Makes a network name safe to show.
 *
 * \param ssid the name as it came over the air
 * \return valid UTF-8 without control characters; free it with g_free()
 */
char *wireless_network_display_name(GBytes *ssid);

/** Returns the name bytes in hexadecimal, a key that tells networks apart.
 *
 * \param ssid the name as it came over the air
 * \return the key; free it with g_free()
 */
char *wireless_network_identity_key(GBytes *ssid);

/** Builds the list of networks to offer.
 *
 * \param access_points            the access points the scan found
 * \param access_point_count       the number of access points
 * \param saved_profiles           the saved Wi-Fi connections
 * \param saved_profile_count      the number of saved connections
 * \param active_access_point_path the access point in use; may be NULL
 * \return struct wireless_network, freed with the array
 */
GPtrArray *wireless_network_list_build(
    const struct wireless_access_point_reading *access_points,
    size_t                                      access_point_count,
    const struct wireless_saved_profile        *saved_profiles,
    size_t                                      saved_profile_count,
    const char                                 *active_access_point_path
);

/** Copies a network deeply.
 *
 * \param network the network
 * \return the copy; free it with wireless_network_free()
 */
struct wireless_network *wireless_network_copy(const struct wireless_network *network);

/** Frees network. NULL is ignored. */
void wireless_network_free(struct wireless_network *network);

#endif
