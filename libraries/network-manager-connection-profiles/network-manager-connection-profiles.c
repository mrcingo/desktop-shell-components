#include <string.h>

#include "network-manager-connection-profiles.h"
#include "system-bus-properties.h"

static const char service_name[]                = "org.freedesktop.NetworkManager";
static const char manager_path[]                = "/org/freedesktop/NetworkManager";
static const char settings_path[]               = "/org/freedesktop/NetworkManager/Settings";
static const char settings_interface[]          = "org.freedesktop.NetworkManager.Settings";
static const char profile_interface[]           = "org.freedesktop.NetworkManager.Settings.Connection";
static const char active_connection_interface[] = "org.freedesktop.NetworkManager.Connection.Active";

/* Caps on what another process can make this one read. */
enum {
    MAXIMUM_PROFILES           = 256,
    MAXIMUM_ACTIVE_CONNECTIONS = 64,
};

static const struct {
    const char               *connection_type;
    enum network_profile_kind kind;
} profile_kinds[] = {
    {"802-11-wireless", NETWORK_PROFILE_KIND_WIRELESS               },
    {"802-3-ethernet",  NETWORK_PROFILE_KIND_WIRED                  },
    {"vpn",             NETWORK_PROFILE_KIND_VIRTUAL_PRIVATE_NETWORK},
    {"wireguard",       NETWORK_PROFILE_KIND_VIRTUAL_PRIVATE_NETWORK},
};

/* NMActiveConnectionState: unknown, activating, activated, deactivating, deactivated. */
static const enum network_profile_activity activities_by_state[] = {
    NETWORK_PROFILE_INACTIVE,
    NETWORK_PROFILE_ACTIVATING,
    NETWORK_PROFILE_ACTIVE,
    NETWORK_PROFILE_DEACTIVATING,
    NETWORK_PROFILE_INACTIVE,
};

enum network_profile_kind
network_profile_kind_from_type(
    const char *connection_type
)
{
    for (size_t i = 0; i < G_N_ELEMENTS(profile_kinds); i++) {
        if (g_strcmp0(connection_type, profile_kinds[i].connection_type) == 0) {
            return profile_kinds[i].kind;
        }
    }

    return NETWORK_PROFILE_KIND_OTHER;
}

enum network_profile_activity
network_profile_activity_from_state(
    uint32_t active_connection_state
)
{
    if (active_connection_state >= G_N_ELEMENTS(activities_by_state)) {
        return NETWORK_PROFILE_INACTIVE;
    }

    return activities_by_state[active_connection_state];
}

static GVariant *
lookup_section(
    GVariant   *settings,
    const char *section_name
)
{
    return g_variant_lookup_value(settings, section_name, G_VARIANT_TYPE_VARDICT);
}

static GBytes *
read_ssid(
    GVariant *settings
)
{
    g_autoptr(GVariant) section = lookup_section(settings, "802-11-wireless");
    g_autoptr(GVariant) ssid    = system_bus_dictionary_lookup(section, "ssid", G_VARIANT_TYPE_BYTESTRING);

    if (ssid == NULL) {
        return NULL;
    }

    return g_variant_get_data_as_bytes(ssid);
}

static char *
name_or_placeholder(
    char *name
)
{
    if (name == NULL) {
        return g_strdup("Unnamed connection");
    }

    return name;
}

static struct network_connection_profile *
read_profile(
    const char *profile_path,
    GVariant   *settings
)
{
    g_autoptr(GVariant) connection_section = lookup_section(settings, "connection");
    g_autofree char    *connection_type    = system_bus_dictionary_lookup_text(connection_section, "type");

    struct network_connection_profile *profile = g_new0(struct network_connection_profile, 1);

    *profile = (struct network_connection_profile){
        .settings_path = g_strdup(profile_path),
        .name          = name_or_placeholder(system_bus_dictionary_lookup_text(connection_section, "id")),
        .kind          = network_profile_kind_from_type(connection_type),
        .ssid          = read_ssid(settings),
    };

    return profile;
}

struct network_connection_profile *
network_connection_profile_from_settings(
    const char *profile_path,
    GVariant   *settings
)
{
    if (settings == NULL) {
        return NULL;
    }

    if (!g_variant_is_of_type(settings, G_VARIANT_TYPE("a{sa{sv}}"))) {
        return NULL;
    }

    return read_profile(profile_path, settings);
}

static GBytes *
reference_bytes(
    GBytes *bytes
)
{
    if (bytes == NULL) {
        return NULL;
    }

    return g_bytes_ref(bytes);
}

struct network_connection_profile *
network_connection_profile_copy(
    const struct network_connection_profile *profile
)
{
    struct network_connection_profile *copy = g_new0(struct network_connection_profile, 1);

    *copy = (struct network_connection_profile){
        .settings_path          = g_strdup(profile->settings_path),
        .name                   = g_strdup(profile->name),
        .kind                   = profile->kind,
        .ssid                   = reference_bytes(profile->ssid),
        .active_connection_path = g_strdup(profile->active_connection_path),
        .activity               = profile->activity,
    };

    return copy;
}

void
network_connection_profile_free(
    struct network_connection_profile *profile
)
{
    if (profile == NULL) {
        return;
    }

    g_free(profile->settings_path);
    g_free(profile->name);
    g_clear_pointer(&profile->ssid, g_bytes_unref);
    g_free(profile->active_connection_path);
    g_free(profile);
}

static GVariant *
read_object_paths(
    GDBusConnection *connection,
    const char      *object_path,
    const char      *interface_name,
    const char      *property_name
)
{
    g_autoptr(GVariant) properties = system_bus_properties_read_all(connection, service_name, object_path, interface_name);

    return system_bus_dictionary_lookup(properties, property_name, G_VARIANT_TYPE_OBJECT_PATH_ARRAY);
}

static struct network_connection_profile *
read_saved_profile(
    GDBusConnection *connection,
    const char      *profile_path
)
{
    g_autoptr(GVariant) reply = system_bus_call_without_arguments(
        connection,
        service_name,
        profile_path,
        profile_interface,
        "GetSettings",
        G_VARIANT_TYPE("(a{sa{sv}})")
    );
    g_autoptr(GVariant) settings = NULL;

    if (reply == NULL) {
        return NULL;
    }

    settings = g_variant_get_child_value(reply, 0);

    return network_connection_profile_from_settings(profile_path, settings);
}

static void
add_saved_profile(
    GDBusConnection *connection,
    GPtrArray       *profiles,
    GVariant        *path
)
{
    struct network_connection_profile *profile = read_saved_profile(connection, g_variant_get_string(path, NULL));

    if (profile != NULL) {
        g_ptr_array_add(profiles, profile);
    }
}

static gsize
count_children(
    GVariant *container
)
{
    if (container == NULL) {
        return 0;
    }

    return g_variant_n_children(container);
}

GPtrArray *
network_connection_profiles_read(
    GDBusConnection *connection
)
{
    g_autoptr(GVariant) paths = read_object_paths(connection, settings_path, settings_interface, "Connections");

    GPtrArray *profiles   = g_ptr_array_new_with_free_func((GDestroyNotify)network_connection_profile_free);
    gsize      path_count = MIN(count_children(paths), MAXIMUM_PROFILES);

    for (gsize i = 0; i < path_count; i++) {
        g_autoptr(GVariant) path = g_variant_get_child_value(paths, i);

        add_saved_profile(connection, profiles, path);
    }

    return profiles;
}

static struct network_connection_profile *
find_profile(
    GPtrArray  *profiles,
    const char *profile_path
)
{
    for (guint i = 0; i < profiles->len; i++) {
        struct network_connection_profile *profile = g_ptr_array_index(profiles, i);

        if (g_strcmp0(profile->settings_path, profile_path) == 0) {
            return profile;
        }
    }

    return NULL;
}

static void
set_activity(
    struct network_connection_profile *profile,
    const char                        *active_connection_path,
    enum network_profile_activity      activity
)
{
    g_free(profile->active_connection_path);

    profile->active_connection_path = g_strdup(active_connection_path);
    profile->activity               = activity;
}

void
network_connection_profiles_mark_active(
    GPtrArray  *profiles,
    const char *profile_path,
    const char *active_connection_path,
    uint32_t    active_connection_state
)
{
    struct network_connection_profile *profile  = find_profile(profiles, profile_path);
    enum network_profile_activity      activity = network_profile_activity_from_state(active_connection_state);

    if (profile == NULL) {
        return;
    }

    set_activity(profile, activity == NETWORK_PROFILE_INACTIVE ? NULL : active_connection_path, activity);
}

static void
mark_every_profile_inactive(
    GPtrArray *profiles
)
{
    for (guint i = 0; i < profiles->len; i++) {
        set_activity(g_ptr_array_index(profiles, i), NULL, NETWORK_PROFILE_INACTIVE);
    }
}

static void
read_active_connection(
    GDBusConnection *connection,
    GPtrArray       *profiles,
    const char      *active_connection_path
)
{
    g_autoptr(GVariant) properties = system_bus_properties_read_all(
        connection,
        service_name,
        active_connection_path,
        active_connection_interface
    );
    g_autofree char *profile_path = system_bus_dictionary_lookup_text(properties, "Connection");

    uint32_t state = 0;

    system_bus_dictionary_lookup_unsigned(properties, "State", &state);
    network_connection_profiles_mark_active(profiles, profile_path, active_connection_path, state);
}

void
network_connection_profiles_read_activity(
    GDBusConnection *connection,
    GPtrArray       *profiles
)
{
    g_autoptr(GVariant) paths = read_object_paths(connection, manager_path, service_name, "ActiveConnections");

    gsize count = MIN(count_children(paths), MAXIMUM_ACTIVE_CONNECTIONS);

    mark_every_profile_inactive(profiles);

    for (gsize i = 0; i < count; i++) {
        g_autoptr(GVariant) path = g_variant_get_child_value(paths, i);

        read_active_connection(connection, profiles, g_variant_get_string(path, NULL));
    }
}
