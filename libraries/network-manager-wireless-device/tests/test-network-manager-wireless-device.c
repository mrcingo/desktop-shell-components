#include <glib.h>

#include "network-manager-wireless-device.h"

static void
test_connecting_states(void)
{
    g_assert_false(network_wireless_device_state_is_connecting(30));
    g_assert_true(network_wireless_device_state_is_connecting(40));
    g_assert_true(network_wireless_device_state_is_connecting(60));
    g_assert_false(network_wireless_device_state_is_connecting(100));
}

static void
assert_access_point(
    const struct wireless_access_point_reading *reading
)
{
    g_assert_cmpstr(reading->object_path, ==, "/ap/1");
    g_assert_cmpuint(g_bytes_get_size(reading->ssid), ==, 2);
    g_assert_cmpuint(reading->strength_percent, ==, 100);
    g_assert_cmpuint(reading->rsn_flags, ==, 0x188);
}

static void
test_access_point_is_read(void)
{
    g_autoptr(GVariant) properties = g_variant_ref_sink(g_variant_new_parsed(
        "{'Ssid': <[byte 0x48, 0x69]>, 'Strength': <byte 0xc8>, 'Flags': <uint32 1>, 'RsnFlags': <uint32 0x188>}"
    ));

    struct wireless_access_point_reading reading = {0};

    g_assert_true(network_wireless_access_point_from_properties("/ap/1", properties, &reading));
    assert_access_point(&reading);
    g_free((char *)reading.object_path);
    g_bytes_unref(reading.ssid);
}

/* A name longer than 802.11 allows, or of another type, means the access point is skipped. */
static void
test_odd_access_points_are_skipped(void)
{
    g_autoptr(GVariant) too_long = g_variant_ref_sink(g_variant_new_parsed(
        "{'Ssid': <[byte 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1]>}"
    ));
    g_autoptr(GVariant) mistyped = g_variant_ref_sink(g_variant_new_parsed("{'Ssid': <'Hi'>}"));

    struct wireless_access_point_reading reading = {0};

    g_assert_false(network_wireless_access_point_from_properties("/ap/2", too_long, &reading));
    g_assert_false(network_wireless_access_point_from_properties("/ap/3", mistyped, &reading));
    g_assert_false(network_wireless_access_point_from_properties("/ap/4", NULL, &reading));
}

static void
test_cleared_reading_is_empty(void)
{
    struct network_wireless_device_reading reading = {.device_path = g_strdup("/device/3"), .wireless_enabled = true};

    network_wireless_device_reading_clear(&reading);

    g_assert_null(reading.device_path);
    g_assert_null(reading.access_points);
    g_assert_false(reading.wireless_enabled);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/network-manager-wireless-device/connecting",   test_connecting_states            },
    {"/network-manager-wireless-device/access-point", test_access_point_is_read         },
    {"/network-manager-wireless-device/odd",          test_odd_access_points_are_skipped},
    {"/network-manager-wireless-device/clear",        test_cleared_reading_is_empty     },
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
