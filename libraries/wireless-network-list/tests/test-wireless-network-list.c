#include <string.h>

#include <glib.h>

#include "wireless-network-list.h"

static GBytes *
name_bytes(
    const char *name
)
{
    return g_bytes_new(name, strlen(name));
}

static void
test_security_follows_key_management(void)
{
    g_assert_cmpint(wireless_network_security_from_flags(0, 0, 0), ==, WIRELESS_NETWORK_SECURITY_OPEN);
    g_assert_cmpint(wireless_network_security_from_flags(1, 0, 0x188), ==, WIRELESS_NETWORK_SECURITY_PERSONAL);
    g_assert_cmpint(wireless_network_security_from_flags(1, 0, 0x588), ==, WIRELESS_NETWORK_SECURITY_PERSONAL);
    g_assert_cmpint(wireless_network_security_from_flags(1, 0, 0x488), ==, WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL);
    g_assert_cmpint(wireless_network_security_from_flags(1, 0x288, 0), ==, WIRELESS_NETWORK_SECURITY_ENTERPRISE);
    g_assert_cmpint(wireless_network_security_from_flags(0, 0, 0x888), ==, WIRELESS_NETWORK_SECURITY_ENHANCED_OPEN);
    g_assert_cmpint(wireless_network_security_from_flags(1, 0, 0), ==, WIRELESS_NETWORK_SECURITY_LEGACY);
}

static void
test_security_kinds_are_described(void)
{
    g_assert_true(wireless_network_security_asks_for_password(WIRELESS_NETWORK_SECURITY_PERSONAL));
    g_assert_true(wireless_network_security_asks_for_password(WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL));
    g_assert_false(wireless_network_security_asks_for_password(WIRELESS_NETWORK_SECURITY_ENHANCED_OPEN));
    g_assert_false(wireless_network_security_is_supported(WIRELESS_NETWORK_SECURITY_ENTERPRISE));
    g_assert_false(wireless_network_security_is_supported(WIRELESS_NETWORK_SECURITY_LEGACY));
    g_assert_true(wireless_network_security_is_supported(WIRELESS_NETWORK_SECURITY_OPEN));
}

/* Names come over the air: control bytes, NUL and broken UTF-8 never reach a label. */
static void
test_names_are_made_safe(void)
{
    g_autoptr(GBytes) hostile = g_bytes_new("Caf\xc3\xa9\n\x00\xff", 8);
    g_autofree char  *shown   = wireless_network_display_name(hostile);

    g_assert_true(g_utf8_validate(shown, -1, NULL));
    g_assert_true(g_str_has_prefix(shown, "Caf\xc3\xa9??"));
    g_assert_null(strchr(shown, '\n'));
}

static void
test_plain_names_stay(void)
{
    g_autoptr(GBytes) plain      = name_bytes("Home");
    g_autofree char  *plain_name = wireless_network_display_name(plain);

    g_assert_cmpstr(plain_name, ==, "Home");
}

static void
test_identity_key_is_hexadecimal(void)
{
    g_autoptr(GBytes) name = g_bytes_new("A\x00z", 3);
    g_autofree char  *key  = wireless_network_identity_key(name);

    g_assert_cmpstr(key, ==, "41007a");
}

/* Home on two access points, a cafe and a hidden network; the weaker Home access point is in use. */
static GPtrArray *
build_merged_networks(void)
{
    g_autoptr(GBytes) home   = name_bytes("Home");
    g_autoptr(GBytes) cafe   = name_bytes("Cafe");
    g_autoptr(GBytes) hidden = g_bytes_new("", 0);

    const struct wireless_access_point_reading access_points[] = {
        {"/ap/1", home,   40, 1, 0, 0x188},
        {"/ap/2", cafe,   90, 0, 0, 0    },
        {"/ap/3", home,   70, 1, 0, 0x188},
        {"/ap/4", hidden, 99, 0, 0, 0    },
    };

    return wireless_network_list_build(access_points, 4, NULL, 0, "/ap/1");
}

/* Two access points of one network are one entry at the stronger signal; hidden ones are left out. */
static void
test_access_points_merge_by_name(void)
{
    g_autoptr(GPtrArray) networks = build_merged_networks();

    const struct wireless_network *first = g_ptr_array_index(networks, 0);

    g_assert_cmpuint(networks->len, ==, 2);
    g_assert_cmpstr(first->display_name, ==, "Home");
    g_assert_true(first->is_active);
    g_assert_cmpuint(first->strength_percent, ==, 70);
    g_assert_cmpstr(first->access_point_path, ==, "/ap/3");
}

static void
assert_names_in_order(
    GPtrArray         *networks,
    const char *const *expected_names
)
{
    for (guint i = 0; i < networks->len; i++) {
        g_assert_cmpstr(((struct wireless_network *)g_ptr_array_index(networks, i))->display_name, ==, expected_names[i]);
    }
}

static void
test_others_sort_by_signal_then_name(void)
{
    g_autoptr(GBytes) bravo   = name_bytes("Bravo");
    g_autoptr(GBytes) alpha   = name_bytes("Alpha");
    g_autoptr(GBytes) charlie = name_bytes("Charlie");

    const struct wireless_access_point_reading access_points[] = {
        {"/ap/1", bravo,   50, 0, 0, 0},
        {"/ap/2", alpha,   50, 0, 0, 0},
        {"/ap/3", charlie, 80, 0, 0, 0},
    };

    g_autoptr(GPtrArray) networks = wireless_network_list_build(access_points, 3, NULL, 0, NULL);

    assert_names_in_order(networks, (const char *const[]){"Charlie", "Alpha", "Bravo"});
}

static void
test_saved_profiles_are_linked(void)
{
    g_autoptr(GBytes) home  = name_bytes("Home");
    g_autoptr(GBytes) other = name_bytes("Elsewhere");

    const struct wireless_access_point_reading access_points[] = {
        {"/ap/1", home, 40, 1, 0, 0x188},
    };
    const struct wireless_saved_profile saved_profiles[] = {
        {"/settings/9", other},
        {"/settings/4", home },
        {"/settings/5", home },
        {"/settings/6", NULL },
    };

    g_autoptr(GPtrArray) networks = wireless_network_list_build(access_points, 1, saved_profiles, 4, NULL);

    const struct wireless_network *network = g_ptr_array_index(networks, 0);

    g_assert_cmpstr(network->saved_profile_path, ==, "/settings/4");
}

static void
test_copies_are_deep(void)
{
    g_autoptr(GPtrArray) networks = build_merged_networks();

    struct wireless_network *copy = wireless_network_copy(g_ptr_array_index(networks, 0));

    g_ptr_array_set_size(networks, 0);
    g_assert_cmpstr(copy->display_name, ==, "Home");
    g_assert_cmpstr(copy->access_point_path, ==, "/ap/3");
    wireless_network_free(copy);
}

static void
test_nothing_found_is_empty(void)
{
    g_autoptr(GPtrArray) networks = wireless_network_list_build(NULL, 0, NULL, 0, NULL);

    g_assert_cmpuint(networks->len, ==, 0);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/wireless-network-list/security",       test_security_follows_key_management},
    {"/wireless-network-list/security-kinds", test_security_kinds_are_described   },
    {"/wireless-network-list/safe-names",     test_names_are_made_safe            },
    {"/wireless-network-list/plain-names",    test_plain_names_stay               },
    {"/wireless-network-list/identity-key",   test_identity_key_is_hexadecimal    },
    {"/wireless-network-list/merge",          test_access_points_merge_by_name    },
    {"/wireless-network-list/order",          test_others_sort_by_signal_then_name},
    {"/wireless-network-list/saved",          test_saved_profiles_are_linked      },
    {"/wireless-network-list/copy",           test_copies_are_deep                },
    {"/wireless-network-list/empty",          test_nothing_found_is_empty         },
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
