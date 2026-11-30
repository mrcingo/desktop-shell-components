#include <string.h>

#include <glib.h>

#include "wireless-profile-settings.h"

static GVariant *
build_settings(
    enum wireless_network_security security,
    const char                    *password
)
{
    g_autoptr(GBytes) ssid = g_bytes_new("Home", 4);

    const struct wireless_profile_details details = {
        .ssid                   = ssid,
        .name                   = "Home",
        .security               = security,
        .password               = password,
        .connects_automatically = true,
    };

    return g_variant_ref_sink(wireless_profile_settings_build(&details));
}

static char *
lookup_text(
    GVariant   *settings,
    const char *section_name,
    const char *key
)
{
    g_autoptr(GVariant) section = g_variant_lookup_value(settings, section_name, G_VARIANT_TYPE_VARDICT);

    const char *text = NULL;

    if (section == NULL) {
        return NULL;
    }

    if (!g_variant_lookup(section, key, "&s", &text)) {
        return NULL;
    }

    return g_strdup(text);
}

static void
assert_text(
    GVariant   *settings,
    const char *section_name,
    const char *key,
    const char *expected_text
)
{
    g_autofree char *text = lookup_text(settings, section_name, key);

    g_assert_cmpstr(text, ==, expected_text);
}

static void
test_password_network(void)
{
    g_autoptr(GVariant) settings       = build_settings(WIRELESS_NETWORK_SECURITY_PERSONAL, "secret12");
    g_autofree char    *key_management = lookup_text(settings, "802-11-wireless-security", "key-mgmt");
    g_autofree char    *password       = lookup_text(settings, "802-11-wireless-security", "psk");
    g_autofree char    *name           = lookup_text(settings, "connection", "id");

    g_assert_cmpstr(key_management, ==, "wpa-psk");
    g_assert_cmpstr(password, ==, "secret12");
    g_assert_cmpstr(name, ==, "Home");
}

static void
test_network_name_is_raw_bytes(void)
{
    g_autoptr(GVariant) settings = build_settings(WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL, "x");
    g_autoptr(GVariant) section  = g_variant_lookup_value(settings, "802-11-wireless", G_VARIANT_TYPE_VARDICT);
    g_autoptr(GVariant) ssid     = g_variant_lookup_value(section, "ssid", G_VARIANT_TYPE_BYTESTRING);
    g_autofree char    *key      = lookup_text(settings, "802-11-wireless-security", "key-mgmt");

    g_assert_cmpmem(g_variant_get_data(ssid), g_variant_get_size(ssid), "Home", 4);
    g_assert_cmpstr(key, ==, "sae");
}

static void
test_open_network_has_no_security(void)
{
    g_autoptr(GVariant) open_settings     = build_settings(WIRELESS_NETWORK_SECURITY_OPEN, NULL);
    g_autoptr(GVariant) enhanced_settings = build_settings(WIRELESS_NETWORK_SECURITY_ENHANCED_OPEN, NULL);
    g_autofree char    *enhanced_key      = lookup_text(enhanced_settings, "802-11-wireless-security", "key-mgmt");
    g_autoptr(GVariant) security          = g_variant_lookup_value(open_settings, "802-11-wireless-security", NULL);

    g_assert_null(security);
    g_assert_cmpstr(enhanced_key, ==, "owe");
}

/* Every other setting, such as a fixed address, stays as it was. */
static void
test_password_is_replaced(void)
{
    g_autoptr(GVariant) saved    = g_variant_ref_sink(g_variant_new_parsed(
        "{'connection': {'id': <'Home'>}, 'ipv4': {'method': <'manual'>},"
        " '802-11-wireless-security': {'key-mgmt': <'wpa-psk'>}}"
    ));
    g_autoptr(GVariant) replaced = g_variant_ref_sink(wireless_profile_settings_replace_password(saved, "newpass99"));

    assert_text(replaced, "802-11-wireless-security", "psk", "newpass99");
    assert_text(replaced, "ipv4", "method", "manual");
    assert_text(replaced, "802-11-wireless-security", "key-mgmt", "wpa-psk");
}

static void
test_odd_settings_are_refused(void)
{
    g_autoptr(GVariant) text = g_variant_ref_sink(g_variant_new_string("settings"));

    g_assert_null(wireless_profile_settings_replace_password(text, "newpass99"));
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/wireless-profile-settings/password-network", test_password_network            },
    {"/wireless-profile-settings/name-bytes",       test_network_name_is_raw_bytes   },
    {"/wireless-profile-settings/open",             test_open_network_has_no_security},
    {"/wireless-profile-settings/replace",          test_password_is_replaced        },
    {"/wireless-profile-settings/odd",              test_odd_settings_are_refused    },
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
