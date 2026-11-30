#include <string.h>

#include "wireless-network-list.h"

/* NetworkManager's NM80211ApFlags and NM80211ApSecurityFlags. */
enum {
    ACCESS_POINT_PRIVACY             = 0x1,
    KEY_MANAGEMENT_PASSWORD          = 0x100,
    KEY_MANAGEMENT_ENTERPRISE        = 0x200,
    KEY_MANAGEMENT_WPA3_PASSWORD     = 0x400,
    KEY_MANAGEMENT_ENHANCED_OPEN     = 0x800,
    KEY_MANAGEMENT_ENHANCED_OPEN_OLD = 0x1000,
    KEY_MANAGEMENT_ENTERPRISE_192    = 0x2000,
};

/* The first match wins: a network offering WPA2 and WPA3 is joined with a WPA2 password, which both accept. */
static const struct {
    uint32_t                       key_management_flags;
    enum wireless_network_security security;
} securities_by_key_management[] = {
    {KEY_MANAGEMENT_ENTERPRISE | KEY_MANAGEMENT_ENTERPRISE_192,       WIRELESS_NETWORK_SECURITY_ENTERPRISE   },
    {KEY_MANAGEMENT_PASSWORD,                                         WIRELESS_NETWORK_SECURITY_PERSONAL     },
    {KEY_MANAGEMENT_WPA3_PASSWORD,                                    WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL},
    {KEY_MANAGEMENT_ENHANCED_OPEN | KEY_MANAGEMENT_ENHANCED_OPEN_OLD, WIRELESS_NETWORK_SECURITY_ENHANCED_OPEN},
};

enum wireless_network_security
wireless_network_security_from_flags(
    uint32_t flags,
    uint32_t wpa_flags,
    uint32_t rsn_flags
)
{
    uint32_t key_management = wpa_flags | rsn_flags;

    for (size_t i = 0; i < G_N_ELEMENTS(securities_by_key_management); i++) {
        if ((key_management & securities_by_key_management[i].key_management_flags) != 0) {
            return securities_by_key_management[i].security;
        }
    }

    if ((flags & ACCESS_POINT_PRIVACY) != 0) {
        return WIRELESS_NETWORK_SECURITY_LEGACY;
    }

    return WIRELESS_NETWORK_SECURITY_OPEN;
}

bool
wireless_network_security_asks_for_password(
    enum wireless_network_security security
)
{
    if (security == WIRELESS_NETWORK_SECURITY_PERSONAL) {
        return true;
    }

    return security == WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL;
}

bool
wireless_network_security_is_supported(
    enum wireless_network_security security
)
{
    if (security == WIRELESS_NETWORK_SECURITY_ENTERPRISE) {
        return false;
    }

    return security != WIRELESS_NETWORK_SECURITY_LEGACY;
}

static bool
is_control_byte(
    unsigned char byte
)
{
    if (byte < 0x20) {
        return true;
    }

    return byte == 0x7f;
}

/* Control bytes, including NUL, would break labels and logs; they show as "?". */
char *
wireless_network_display_name(
    GBytes *ssid
)
{
    gsize                name_length = 0;
    const unsigned char *name_bytes  = g_bytes_get_data(ssid, &name_length);

    g_autofree char *visible = g_malloc(name_length + 1);

    for (gsize i = 0; i < name_length; i++) {
        visible[i] = is_control_byte(name_bytes[i]) ? '?' : (char)name_bytes[i];
    }

    visible[name_length] = '\0';

    return g_utf8_make_valid(visible, (gssize)name_length);
}

char *
wireless_network_identity_key(
    GBytes *ssid
)
{
    gsize                name_length = 0;
    const unsigned char *name_bytes  = g_bytes_get_data(ssid, &name_length);
    GString             *key         = g_string_sized_new(name_length * 2);

    for (gsize i = 0; i < name_length; i++) {
        g_string_append_printf(key, "%02x", name_bytes[i]);
    }

    return g_string_free(key, FALSE);
}

struct wireless_network *
wireless_network_copy(
    const struct wireless_network *network
)
{
    struct wireless_network *copy = g_new0(struct wireless_network, 1);

    *copy = (struct wireless_network){
        .display_name       = g_strdup(network->display_name),
        .ssid               = g_bytes_ref(network->ssid),
        .access_point_path  = g_strdup(network->access_point_path),
        .strength_percent   = network->strength_percent,
        .security           = network->security,
        .is_active          = network->is_active,
        .saved_profile_path = g_strdup(network->saved_profile_path),
    };

    return copy;
}

void
wireless_network_free(
    struct wireless_network *network
)
{
    if (network == NULL) {
        return;
    }

    g_free(network->display_name);
    g_bytes_unref(network->ssid);
    g_free(network->access_point_path);
    g_free(network->saved_profile_path);
    g_free(network);
}

static bool
is_hidden_network(
    const struct wireless_access_point_reading *access_point
)
{
    if (access_point->ssid == NULL) {
        return true;
    }

    return g_bytes_get_size(access_point->ssid) == 0;
}

static struct wireless_network *
find_network_named(
    GPtrArray *networks,
    GBytes    *ssid
)
{
    for (guint i = 0; i < networks->len; i++) {
        struct wireless_network *network = g_ptr_array_index(networks, i);

        if (g_bytes_equal(network->ssid, ssid)) {
            return network;
        }
    }

    return NULL;
}

static void
take_access_point_values(
    struct wireless_network                    *network,
    const struct wireless_access_point_reading *access_point
)
{
    g_free(network->access_point_path);

    network->access_point_path = g_strdup(access_point->object_path);
    network->strength_percent  = MIN(access_point->strength_percent, 100);
    network->security          = wireless_network_security_from_flags(
        access_point->flags,
        access_point->wpa_flags,
        access_point->rsn_flags
    );
}

static struct wireless_network *
create_network(
    const struct wireless_access_point_reading *access_point
)
{
    struct wireless_network *network = g_new0(struct wireless_network, 1);

    network->ssid         = g_bytes_ref(access_point->ssid);
    network->display_name = wireless_network_display_name(access_point->ssid);

    take_access_point_values(network, access_point);

    return network;
}

static void
add_access_point(
    GPtrArray                                  *networks,
    const struct wireless_access_point_reading *access_point,
    const char                                 *active_access_point_path
)
{
    struct wireless_network *network = find_network_named(networks, access_point->ssid);

    if (network == NULL) {
        network = create_network(access_point);

        g_ptr_array_add(networks, network);
    } else if (access_point->strength_percent > network->strength_percent) {
        take_access_point_values(network, access_point);
    }

    network->is_active |= g_strcmp0(access_point->object_path, active_access_point_path) == 0;
}

static void
link_saved_profile(
    GPtrArray                           *networks,
    const struct wireless_saved_profile *saved_profile
)
{
    struct wireless_network *network = find_network_named(networks, saved_profile->ssid);

    if (network == NULL) {
        return;
    }

    if (network->saved_profile_path == NULL) {
        network->saved_profile_path = g_strdup(saved_profile->settings_path);
    }
}

/* The network in use first, then the stronger signal, then the name. */
static int
compare_networks(
    const void *first_pointer,
    const void *second_pointer
)
{
    const struct wireless_network *first  = *(struct wireless_network *const *)first_pointer;
    const struct wireless_network *second = *(struct wireless_network *const *)second_pointer;

    if (first->is_active != second->is_active) {
        return first->is_active ? -1 : 1;
    }

    if (first->strength_percent != second->strength_percent) {
        return first->strength_percent > second->strength_percent ? -1 : 1;
    }

    return g_utf8_collate(first->display_name, second->display_name);
}

static void
add_visible_access_points(
    GPtrArray                                  *networks,
    const struct wireless_access_point_reading *access_points,
    size_t                                      access_point_count,
    const char                                 *active_access_point_path
)
{
    for (size_t i = 0; i < access_point_count; i++) {
        if (!is_hidden_network(&access_points[i])) {
            add_access_point(networks, &access_points[i], active_access_point_path);
        }
    }
}

static void
link_saved_profiles(
    GPtrArray                           *networks,
    const struct wireless_saved_profile *saved_profiles,
    size_t                               saved_profile_count
)
{
    for (size_t i = 0; i < saved_profile_count; i++) {
        if (saved_profiles[i].ssid != NULL) {
            link_saved_profile(networks, &saved_profiles[i]);
        }
    }
}

GPtrArray *
wireless_network_list_build(
    const struct wireless_access_point_reading *access_points,
    size_t                                      access_point_count,
    const struct wireless_saved_profile        *saved_profiles,
    size_t                                      saved_profile_count,
    const char                                 *active_access_point_path
)
{
    GPtrArray *networks = g_ptr_array_new_with_free_func((GDestroyNotify)wireless_network_free);

    add_visible_access_points(networks, access_points, access_point_count, active_access_point_path);
    link_saved_profiles(networks, saved_profiles, saved_profile_count);
    g_ptr_array_sort(networks, compare_networks);

    return networks;
}
