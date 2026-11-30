#include <string.h>

#include <glib.h>

#include "network-manager-connection-overview.h"

static GPtrArray *
saved_home_profile(void)
{
    g_autoptr(GVariant) settings = g_variant_ref_sink(g_variant_new_parsed(
        "{'connection': {'id': <'Home'>, 'type': <'802-11-wireless'>},"
        " '802-11-wireless': {'ssid': <[byte 0x48, 0x6f, 0x6d, 0x65]>}}"
    ));

    GPtrArray *profiles = g_ptr_array_new_with_free_func((GDestroyNotify)network_connection_profile_free);

    g_ptr_array_add(profiles, network_connection_profile_from_settings("/settings/1", settings));

    return profiles;
}

static void
add_access_point(
    struct network_wireless_device_reading *reading,
    const char                             *object_path,
    const char                             *name
)
{
    struct wireless_access_point_reading access_point = {
        .object_path      = g_strdup(object_path),
        .ssid             = g_bytes_new(name, strlen(name)),
        .strength_percent = 60,
    };

    g_array_append_val(reading->access_points, access_point);
}

static void
fill_device_reading(
    struct network_wireless_device_reading *reading
)
{
    *reading = (struct network_wireless_device_reading){
        .service_is_running       = true,
        .wireless_enabled         = true,
        .device_path              = g_strdup("/device/3"),
        .device_state             = 50,
        .active_access_point_path = g_strdup("/ap/2"),
        .access_points            = g_array_new(FALSE, TRUE, sizeof(struct wireless_access_point_reading)),
    };
}

static void
free_access_points(
    struct network_wireless_device_reading *reading
)
{
    for (guint i = 0; i < reading->access_points->len; i++) {
        struct wireless_access_point_reading *access_point = &g_array_index(
            reading->access_points,
            struct wireless_access_point_reading,
            i
        );

        g_free((char *)access_point->object_path);
        g_bytes_unref(access_point->ssid);
    }

    g_clear_pointer(&reading->access_points, g_array_unref);
}

static void
free_reading(
    struct network_wireless_device_reading *reading
)
{
    free_access_points(reading);
    network_wireless_device_reading_clear(reading);
}

static void
build_overview_of_two_networks(
    struct network_connection_overview *overview
)
{
    struct network_wireless_device_reading reading = {0};

    g_autoptr(GPtrArray) profiles = saved_home_profile();

    fill_device_reading(&reading);
    add_access_point(&reading, "/ap/1", "Cafe");
    add_access_point(&reading, "/ap/2", "Home");
    network_connection_overview_build(overview, &reading, profiles);
    free_reading(&reading);
}

/* Saved connections attach to the networks in reach; the device's state says it is connecting. */
static void
test_readings_combine(void)
{
    struct network_connection_overview overview = {0};

    build_overview_of_two_networks(&overview);

    const struct wireless_network *first = g_ptr_array_index(overview.wireless_networks, 0);

    g_assert_true(overview.wireless_is_connecting);
    g_assert_cmpstr(first->display_name, ==, "Home");
    g_assert_cmpstr(first->saved_profile_path, ==, "/settings/1");
    network_connection_overview_clear(&overview);
}

/* Without NetworkManager: nothing to show, nothing crashes. */
static void
test_missing_service_is_empty(void)
{
    struct network_wireless_device_reading reading  = {0};
    struct network_connection_overview     overview = {0};

    g_autoptr(GPtrArray) profiles = g_ptr_array_new();

    network_connection_overview_build(&overview, &reading, profiles);

    g_assert_false(overview.service_is_running);
    g_assert_cmpuint(overview.wireless_networks->len, ==, 0);
    network_connection_overview_clear(&overview);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/network-manager-connection-overview/combine", test_readings_combine        },
    {"/network-manager-connection-overview/missing", test_missing_service_is_empty},
};

int
main(
    int   argc,
    char *argv[]
)
{
    g_test_init(&argc, &argv, NULL);

    for (size_t i = 0; i < G_N_ELEMENTS(registered_tests); i++) {
        g_test_add_func(registered_tests[i].test_path, registered_tests[i].test_function);
    }

    return g_test_run();
}
