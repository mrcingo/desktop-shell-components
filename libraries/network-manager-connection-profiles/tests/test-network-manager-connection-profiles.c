#include <string.h>

#include <glib.h>

#include "network-manager-connection-profiles.h"

static void
test_types_map_to_kinds(void)
{
    g_assert_cmpint(network_profile_kind_from_type("802-11-wireless"), ==, NETWORK_PROFILE_KIND_WIRELESS);
    g_assert_cmpint(network_profile_kind_from_type("802-3-ethernet"), ==, NETWORK_PROFILE_KIND_WIRED);
    g_assert_cmpint(network_profile_kind_from_type("wireguard"), ==, NETWORK_PROFILE_KIND_VIRTUAL_PRIVATE_NETWORK);
    g_assert_cmpint(network_profile_kind_from_type("loopback"), ==, NETWORK_PROFILE_KIND_OTHER);
    g_assert_cmpint(network_profile_kind_from_type(NULL), ==, NETWORK_PROFILE_KIND_OTHER);
}

static void
test_states_map_to_activities(void)
{
    g_assert_cmpint(network_profile_activity_from_state(1), ==, NETWORK_PROFILE_ACTIVATING);
    g_assert_cmpint(network_profile_activity_from_state(2), ==, NETWORK_PROFILE_ACTIVE);
    g_assert_cmpint(network_profile_activity_from_state(4), ==, NETWORK_PROFILE_INACTIVE);
    g_assert_cmpint(network_profile_activity_from_state(99), ==, NETWORK_PROFILE_INACTIVE);
}

static void
test_wireless_settings_are_read(void)
{
    g_autoptr(GVariant) settings = g_variant_ref_sink(g_variant_new_parsed(
        "{'connection': {'id': <'Home'>, 'type': <'802-11-wireless'>},"
        " '802-11-wireless': {'ssid': <[byte 0x48, 0x6f, 0x6d, 0x65]>}}"
    ));

    struct network_connection_profile *profile = network_connection_profile_from_settings("/settings/1", settings);

    g_assert_nonnull(profile);
    g_assert_cmpstr(profile->name, ==, "Home");
    g_assert_cmpint(profile->kind, ==, NETWORK_PROFILE_KIND_WIRELESS);
    g_assert_cmpmem(g_bytes_get_data(profile->ssid, NULL), g_bytes_get_size(profile->ssid), "Home", 4);
    network_connection_profile_free(profile);
}

/* Members of another type, or missing ones, read as absent. */
static void
test_odd_settings_read_as_absent(void)
{
    g_autoptr(GVariant) mistyped = g_variant_ref_sink(
        g_variant_new_parsed("{'connection': {'id': <7>, 'type': <'vpn'>}, '802-11-wireless': {'ssid': <'Home'>}}")
    );

    struct network_connection_profile *profile = network_connection_profile_from_settings("/settings/2", mistyped);

    g_assert_cmpstr(profile->name, ==, "Unnamed connection");
    g_assert_cmpint(profile->kind, ==, NETWORK_PROFILE_KIND_VIRTUAL_PRIVATE_NETWORK);
    g_assert_null(profile->ssid);
    network_connection_profile_free(profile);
}

static void
test_other_values_are_not_settings(void)
{
    g_autoptr(GVariant) not_settings = g_variant_ref_sink(g_variant_new_parsed("'text'"));

    g_assert_null(network_connection_profile_from_settings("/settings/3", not_settings));
    g_assert_null(network_connection_profile_from_settings("/settings/4", NULL));
}

static GPtrArray *
two_profiles(void)
{
    g_autoptr(GVariant) settings = g_variant_ref_sink(g_variant_new_parsed("{'connection': {'id': <'Wired'>}}"));

    GPtrArray *profiles = g_ptr_array_new_with_free_func((GDestroyNotify)network_connection_profile_free);

    g_ptr_array_add(profiles, network_connection_profile_from_settings("/settings/1", settings));
    g_ptr_array_add(profiles, network_connection_profile_from_settings("/settings/2", settings));

    return profiles;
}

static void
test_activity_is_marked(void)
{
    g_autoptr(GPtrArray) profiles = two_profiles();

    const struct network_connection_profile *second = g_ptr_array_index(profiles, 1);

    network_connection_profiles_mark_active(profiles, "/settings/2", "/active/5", 2);
    g_assert_cmpint(second->activity, ==, NETWORK_PROFILE_ACTIVE);
    g_assert_cmpstr(second->active_connection_path, ==, "/active/5");
}

/* A finished connection forgets its path; unknown profiles change nothing. */
static void
test_deactivation_is_marked(void)
{
    g_autoptr(GPtrArray) profiles = two_profiles();

    const struct network_connection_profile *second = g_ptr_array_index(profiles, 1);

    network_connection_profiles_mark_active(profiles, "/settings/2", "/active/5", 4);
    network_connection_profiles_mark_active(profiles, "/settings/9", "/active/6", 2);
    network_connection_profiles_mark_active(profiles, NULL, NULL, 2);
    g_assert_cmpint(second->activity, ==, NETWORK_PROFILE_INACTIVE);
    g_assert_null(second->active_connection_path);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/network-manager-connection-profiles/kinds",        test_types_map_to_kinds           },
    {"/network-manager-connection-profiles/activities",   test_states_map_to_activities     },
    {"/network-manager-connection-profiles/wireless",     test_wireless_settings_are_read   },
    {"/network-manager-connection-profiles/odd",          test_odd_settings_read_as_absent  },
    {"/network-manager-connection-profiles/activity",     test_activity_is_marked           },
    {"/network-manager-connection-profiles/deactivate",   test_deactivation_is_marked       },
    {"/network-manager-connection-profiles/not-settings", test_other_values_are_not_settings},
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
