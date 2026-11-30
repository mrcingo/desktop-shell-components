#include "network-manager-connection-overview.h"
#include "system-bus-properties.h"

static const char service_name[]         = "org.freedesktop.NetworkManager";
static const char settings_path_prefix[] = "/org/freedesktop/NetworkManager/Settings";

/* Signals arriving within this time cause one reading. */
static const guint coalescing_milliseconds = 250;

struct network_connection_overview_watch {
    GDBusConnection                                  *connection;
    struct system_bus_service_watch                  *service_watch;
    guint                                             reading_source;
    bool                                              profiles_changed;
    GPtrArray                                        *profiles;
    struct network_connection_overview                overview;
    const struct network_connection_overview_handler *handler;
    void                                             *user_data;
};

static void
add_saved_wireless_profile(
    GArray                                  *saved_profiles,
    const struct network_connection_profile *profile
)
{
    const struct wireless_saved_profile saved_profile = {profile->settings_path, profile->ssid};

    if (profile->kind == NETWORK_PROFILE_KIND_WIRELESS) {
        g_array_append_val(saved_profiles, saved_profile);
    }
}

static GArray *
collect_saved_wireless_profiles(
    GPtrArray *profiles
)
{
    GArray *saved_profiles = g_array_new(FALSE, FALSE, sizeof(struct wireless_saved_profile));

    for (guint i = 0; i < profiles->len; i++) {
        add_saved_wireless_profile(saved_profiles, g_ptr_array_index(profiles, i));
    }

    return saved_profiles;
}

static GPtrArray *
build_wireless_networks(
    const struct network_wireless_device_reading *device_reading,
    GPtrArray                                    *profiles
)
{
    g_autoptr(GArray) saved_profiles = collect_saved_wireless_profiles(profiles);

    GArray *access_points = device_reading->access_points;

    return wireless_network_list_build(
        access_points == NULL ? NULL : (const struct wireless_access_point_reading *)access_points->data,
        access_points == NULL ? 0 : access_points->len,
        (const struct wireless_saved_profile *)saved_profiles->data,
        saved_profiles->len,
        device_reading->active_access_point_path
    );
}

void
network_connection_overview_build(
    struct network_connection_overview           *overview,
    const struct network_wireless_device_reading *device_reading,
    GPtrArray                                    *profiles
)
{
    network_connection_overview_clear(overview);

    *overview = (struct network_connection_overview){
        .service_is_running        = device_reading->service_is_running,
        .wireless_enabled          = device_reading->wireless_enabled,
        .wireless_hardware_enabled = device_reading->wireless_hardware_enabled,
        .wireless_is_connecting    = network_wireless_device_state_is_connecting(device_reading->device_state),
        .wireless_device_path      = g_strdup(device_reading->device_path),
        .wireless_networks         = build_wireless_networks(device_reading, profiles),
        .profiles                  = g_ptr_array_ref(profiles),
    };
}

void
network_connection_overview_clear(
    struct network_connection_overview *overview
)
{
    g_free(overview->wireless_device_path);
    g_clear_pointer(&overview->wireless_networks, g_ptr_array_unref);
    g_clear_pointer(&overview->profiles, g_ptr_array_unref);

    *overview = (struct network_connection_overview){0};
}

static void
read_profiles_if_changed(
    struct network_connection_overview_watch *watch
)
{
    if (!watch->profiles_changed) {
        return;
    }

    g_clear_pointer(&watch->profiles, g_ptr_array_unref);

    watch->profiles         = network_connection_profiles_read(watch->connection);
    watch->profiles_changed = false;
}

static void
read_everything(
    struct network_connection_overview_watch *watch
)
{
    struct network_wireless_device_reading device_reading = {0};

    read_profiles_if_changed(watch);
    network_connection_profiles_read_activity(watch->connection, watch->profiles);
    network_wireless_device_read(watch->connection, &device_reading);
    network_connection_overview_build(&watch->overview, &device_reading, watch->profiles);
    network_wireless_device_reading_clear(&device_reading);
}

static gboolean
read_after_signals(
    void *user_data
)
{
    struct network_connection_overview_watch *watch = user_data;

    watch->reading_source = 0;

    read_everything(watch);
    watch->handler->handle_overview_changed(watch->user_data, &watch->overview);

    return G_SOURCE_REMOVE;
}

/* A restart (no path) or a signal from the settings may have changed saved connections. */
static bool
concerns_profiles(
    const char *object_path
)
{
    if (object_path == NULL) {
        return true;
    }

    return g_str_has_prefix(object_path, settings_path_prefix);
}

static void
handle_service_signal(
    void       *user_data,
    const char *object_path
)
{
    struct network_connection_overview_watch *watch = user_data;

    watch->profiles_changed |= concerns_profiles(object_path);

    if (watch->reading_source == 0) {
        watch->reading_source = g_timeout_add(coalescing_milliseconds, read_after_signals, watch);
    }
}

struct network_connection_overview_watch *
network_connection_overview_watch_create(
    GDBusConnection                                  *connection,
    const struct network_connection_overview_handler *handler,
    void                                             *user_data
)
{
    struct network_connection_overview_watch *watch = g_new0(struct network_connection_overview_watch, 1);

    *watch = (struct network_connection_overview_watch){
        .connection       = g_object_ref(connection),
        .profiles_changed = true,
        .handler          = handler,
        .user_data        = user_data,
    };

    read_everything(watch);

    watch->service_watch = system_bus_service_watch_create(connection, service_name, handle_service_signal, watch);

    return watch;
}

static void
release_readings(
    struct network_connection_overview_watch *watch
)
{
    network_connection_overview_clear(&watch->overview);
    g_clear_pointer(&watch->profiles, g_ptr_array_unref);
}

void
network_connection_overview_watch_destroy(
    struct network_connection_overview_watch *watch
)
{
    if (watch == NULL) {
        return;
    }

    system_bus_service_watch_destroy(watch->service_watch);
    g_clear_handle_id(&watch->reading_source, g_source_remove);
    release_readings(watch);
    g_object_unref(watch->connection);
    g_free(watch);
}

const struct network_connection_overview *
network_connection_overview_watch_get(
    const struct network_connection_overview_watch *watch
)
{
    return &watch->overview;
}
