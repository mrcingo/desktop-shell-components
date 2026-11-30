#include "network-manager-wireless-device.h"
#include "system-bus-properties.h"

static const char service_name[]           = "org.freedesktop.NetworkManager";
static const char manager_path[]           = "/org/freedesktop/NetworkManager";
static const char device_interface[]       = "org.freedesktop.NetworkManager.Device";
static const char wireless_interface[]     = "org.freedesktop.NetworkManager.Device.Wireless";
static const char access_point_interface[] = "org.freedesktop.NetworkManager.AccessPoint";

enum {
    WIRELESS_DEVICE_TYPE         = 2,
    FIRST_CONNECTING_STATE       = 40,  // NM_DEVICE_STATE_PREPARE
    ACTIVATED_STATE              = 100, // NM_DEVICE_STATE_ACTIVATED
    MAXIMUM_DEVICES              = 64,  // caps on what another process can make this one read
    MAXIMUM_ACCESS_POINTS        = 256,
    MAXIMUM_NETWORK_NAME_LENGTH  = 32, // IEEE 802.11
    MAXIMUM_SIGNAL_STRENGTH_SEEN = 100,
};

bool
network_wireless_device_state_is_connecting(
    uint32_t device_state
)
{
    if (device_state < FIRST_CONNECTING_STATE) {
        return false;
    }

    return device_state < ACTIVATED_STATE;
}

static void
clear_access_point(
    void *element
)
{
    struct wireless_access_point_reading *reading = element;

    g_free((char *)reading->object_path);
    g_clear_pointer(&reading->ssid, g_bytes_unref);
}

static GBytes *
read_network_name(
    GVariant *properties
)
{
    g_autoptr(GVariant) ssid = system_bus_dictionary_lookup(properties, "Ssid", G_VARIANT_TYPE_BYTESTRING);

    if (ssid == NULL) {
        return NULL;
    }

    if (g_variant_n_children(ssid) > MAXIMUM_NETWORK_NAME_LENGTH) {
        return NULL;
    }

    return g_variant_get_data_as_bytes(ssid);
}

static unsigned
read_strength(
    GVariant *properties
)
{
    g_autoptr(GVariant) strength = system_bus_dictionary_lookup(properties, "Strength", G_VARIANT_TYPE_BYTE);

    if (strength == NULL) {
        return 0;
    }

    return MIN(g_variant_get_byte(strength), MAXIMUM_SIGNAL_STRENGTH_SEEN);
}

static void
read_security_flags(
    GVariant                             *properties,
    struct wireless_access_point_reading *reading
)
{
    system_bus_dictionary_lookup_unsigned(properties, "Flags", &reading->flags);
    system_bus_dictionary_lookup_unsigned(properties, "WpaFlags", &reading->wpa_flags);
    system_bus_dictionary_lookup_unsigned(properties, "RsnFlags", &reading->rsn_flags);
}

bool
network_wireless_access_point_from_properties(
    const char                           *object_path,
    GVariant                             *properties,
    struct wireless_access_point_reading *reading
)
{
    GBytes *ssid = read_network_name(properties);

    if (ssid == NULL) {
        return false;
    }

    *reading = (struct wireless_access_point_reading){
        .object_path      = g_strdup(object_path),
        .ssid             = ssid,
        .strength_percent = read_strength(properties),
    };

    read_security_flags(properties, reading);

    return true;
}

/* NetworkManager uses "/" for "no object". */
static char *
take_object_path(
    char *object_path
)
{
    if (g_strcmp0(object_path, "/") == 0) {
        g_clear_pointer(&object_path, g_free);
    }

    return object_path;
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

static bool
is_wireless_device(
    GDBusConnection *connection,
    const char      *device_path
)
{
    g_autoptr(GVariant) properties = system_bus_properties_read_all(connection, service_name, device_path, device_interface);

    uint32_t device_type = 0;

    if (!system_bus_dictionary_lookup_unsigned(properties, "DeviceType", &device_type)) {
        return false;
    }

    return device_type == WIRELESS_DEVICE_TYPE;
}

static char *
find_wireless_device(
    GDBusConnection *connection,
    GVariant        *manager_properties
)
{
    g_autoptr(GVariant) devices = system_bus_dictionary_lookup(manager_properties, "Devices", G_VARIANT_TYPE_OBJECT_PATH_ARRAY);

    gsize count = MIN(count_children(devices), MAXIMUM_DEVICES);

    for (gsize i = 0; i < count; i++) {
        g_autoptr(GVariant) path = g_variant_get_child_value(devices, i);

        if (is_wireless_device(connection, g_variant_get_string(path, NULL))) {
            return g_variant_dup_string(path, NULL);
        }
    }

    return NULL;
}

static void
read_manager(
    GDBusConnection                        *connection,
    GVariant                               *manager_properties,
    struct network_wireless_device_reading *reading
)
{
    reading->service_is_running = true;
    reading->wireless_enabled   = system_bus_dictionary_lookup_boolean(manager_properties, "WirelessEnabled", false);

    reading
        ->wireless_hardware_enabled = system_bus_dictionary_lookup_boolean(manager_properties, "WirelessHardwareEnabled", true);

    reading->device_path = find_wireless_device(connection, manager_properties);
}

static void
add_access_point(
    GDBusConnection                        *connection,
    struct network_wireless_device_reading *reading,
    const char                             *access_point_path
)
{
    g_autoptr(GVariant)
        properties = system_bus_properties_read_all(connection, service_name, access_point_path, access_point_interface);

    struct wireless_access_point_reading access_point = {0};

    if (network_wireless_access_point_from_properties(access_point_path, properties, &access_point)) {
        g_array_append_val(reading->access_points, access_point);
    }
}

static void
read_access_points(
    GDBusConnection                        *connection,
    GVariant                               *wireless_properties,
    struct network_wireless_device_reading *reading
)
{
    g_autoptr(GVariant) paths = system_bus_dictionary_lookup(
        wireless_properties,
        "AccessPoints",
        G_VARIANT_TYPE_OBJECT_PATH_ARRAY
    );

    gsize count = MIN(count_children(paths), MAXIMUM_ACCESS_POINTS);

    for (gsize i = 0; i < count; i++) {
        g_autoptr(GVariant) path = g_variant_get_child_value(paths, i);

        add_access_point(connection, reading, g_variant_get_string(path, NULL));
    }
}

static void
read_device(
    GDBusConnection                        *connection,
    struct network_wireless_device_reading *reading
)
{
    g_autoptr(GVariant)
        device_properties = system_bus_properties_read_all(connection, service_name, reading->device_path, device_interface);
    g_autoptr(GVariant) wireless_properties = system_bus_properties_read_all(
        connection,
        service_name,
        reading->device_path,
        wireless_interface
    );

    system_bus_dictionary_lookup_unsigned(device_properties, "State", &reading->device_state);

    reading->active_access_point_path = take_object_path(
        system_bus_dictionary_lookup_text(wireless_properties, "ActiveAccessPoint")
    );

    read_access_points(connection, wireless_properties, reading);
}

static GArray *
create_access_point_array(void)
{
    GArray *access_points = g_array_new(FALSE, TRUE, sizeof(struct wireless_access_point_reading));

    g_array_set_clear_func(access_points, clear_access_point);

    return access_points;
}

static void
start_empty_reading(
    struct network_wireless_device_reading *reading
)
{
    network_wireless_device_reading_clear(reading);

    reading->access_points = create_access_point_array();
}

void
network_wireless_device_read(
    GDBusConnection                        *connection,
    struct network_wireless_device_reading *reading
)
{
    g_autoptr(GVariant)
        manager_properties = system_bus_properties_read_all(connection, service_name, manager_path, service_name);

    start_empty_reading(reading);

    if (manager_properties == NULL) {
        return;
    }

    read_manager(connection, manager_properties, reading);

    if (reading->device_path != NULL) {
        read_device(connection, reading);
    }
}

void
network_wireless_device_reading_clear(
    struct network_wireless_device_reading *reading
)
{
    g_free(reading->device_path);
    g_free(reading->active_access_point_path);
    g_clear_pointer(&reading->access_points, g_array_unref);

    *reading = (struct network_wireless_device_reading){0};
}
