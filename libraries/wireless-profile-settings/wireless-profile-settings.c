#define _DEFAULT_SOURCE // explicit_bzero(), provided by glibc and musl

#include <string.h>

#include "wireless-profile-settings.h"

static const char security_section_name[] = "802-11-wireless-security";

static const char *const key_managements[] = {
    [WIRELESS_NETWORK_SECURITY_OPEN]          = NULL,
    [WIRELESS_NETWORK_SECURITY_ENHANCED_OPEN] = "owe",
    [WIRELESS_NETWORK_SECURITY_PERSONAL]      = "wpa-psk",
    [WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL] = "sae",
    [WIRELESS_NETWORK_SECURITY_ENTERPRISE]    = NULL,
    [WIRELESS_NETWORK_SECURITY_LEGACY]        = NULL,
};

static void
wipe_and_free_text(
    void *text
)
{
    explicit_bzero(text, strlen(text));
    g_free(text);
}

/* A string value whose bytes are wiped when the value is freed. */
static GVariant *
create_wiped_string(
    const char *text
)
{
    char   *copy  = g_strdup(text);
    GBytes *bytes = g_bytes_new_with_free_func(copy, strlen(copy) + 1, wipe_and_free_text, copy);

    GVariant *value = g_variant_new_from_bytes(G_VARIANT_TYPE_STRING, bytes, TRUE);

    g_bytes_unref(bytes);

    return value;
}

static const char *
key_management_of(
    enum wireless_network_security security
)
{
    if ((size_t)security >= G_N_ELEMENTS(key_managements)) {
        return NULL;
    }

    return key_managements[security];
}

static GVariant *
build_connection_section(
    const struct wireless_profile_details *details
)
{
    GVariantDict section;

    g_variant_dict_init(&section, NULL);
    g_variant_dict_insert(&section, "id", "s", details->name);
    g_variant_dict_insert(&section, "type", "s", "802-11-wireless");
    g_variant_dict_insert(&section, "autoconnect", "b", details->connects_automatically);

    return g_variant_dict_end(&section);
}

static GVariant *
build_wireless_section(
    const struct wireless_profile_details *details
)
{
    gsize         name_length = 0;
    gconstpointer name_bytes  = g_bytes_get_data(details->ssid, &name_length);
    GVariantDict  section;

    g_variant_dict_init(&section, NULL);
    g_variant_dict_insert_value(&section, "ssid", g_variant_new_fixed_array(G_VARIANT_TYPE_BYTE, name_bytes, name_length, 1));
    g_variant_dict_insert(&section, "mode", "s", "infrastructure");

    return g_variant_dict_end(&section);
}

static GVariant *
build_security_section(
    const char *key_management,
    const char *password
)
{
    GVariantDict section;

    g_variant_dict_init(&section, NULL);
    g_variant_dict_insert(&section, "key-mgmt", "s", key_management);

    if (password != NULL) {
        g_variant_dict_insert_value(&section, "psk", create_wiped_string(password));
    }

    return g_variant_dict_end(&section);
}

/* Open networks have no security section. */
static void
add_security_section(
    GVariantBuilder                       *settings,
    const struct wireless_profile_details *details
)
{
    const char *key_management = key_management_of(details->security);

    if (key_management == NULL) {
        return;
    }

    g_variant_builder_add(
        settings,
        "{s@a{sv}}",
        security_section_name,
        build_security_section(key_management, details->password)
    );
}

GVariant *
wireless_profile_settings_build(
    const struct wireless_profile_details *details
)
{
    GVariantBuilder settings;

    g_variant_builder_init(&settings, G_VARIANT_TYPE("a{sa{sv}}"));
    g_variant_builder_add(&settings, "{s@a{sv}}", "connection", build_connection_section(details));
    g_variant_builder_add(&settings, "{s@a{sv}}", "802-11-wireless", build_wireless_section(details));
    add_security_section(&settings, details);

    return g_variant_builder_end(&settings);
}

static GVariant *
replace_section_password(
    GVariant   *section,
    const char *password
)
{
    GVariantDict replaced;

    g_variant_dict_init(&replaced, section);
    g_variant_dict_insert_value(&replaced, "psk", create_wiped_string(password));

    return g_variant_dict_end(&replaced);
}

static void
copy_section(
    GVariantBuilder *settings,
    GVariant        *entry,
    const char      *password
)
{
    const char *section_name = NULL;

    g_autoptr(GVariant) section = NULL;

    g_variant_get(entry, "{&s@a{sv}}", &section_name, &section);

    if (strcmp(section_name, security_section_name) == 0) {
        g_variant_builder_add(settings, "{s@a{sv}}", section_name, replace_section_password(section, password));
        return;
    }

    g_variant_builder_add(settings, "{s@a{sv}}", section_name, section);
}

static void
copy_sections(
    GVariantBuilder *replaced,
    GVariant        *settings,
    const char      *password
)
{
    GVariantIter entries;
    GVariant    *entry = NULL;

    g_variant_iter_init(&entries, settings);

    while ((entry = g_variant_iter_next_value(&entries)) != NULL) {
        copy_section(replaced, entry, password);
        g_variant_unref(entry);
    }
}

GVariant *
wireless_profile_settings_replace_password(
    GVariant   *settings,
    const char *password
)
{
    GVariantBuilder replaced;

    if (!g_variant_is_of_type(settings, G_VARIANT_TYPE("a{sa{sv}}"))) {
        return NULL;
    }

    g_variant_builder_init(&replaced, G_VARIANT_TYPE("a{sa{sv}}"));
    copy_sections(&replaced, settings, password);

    return g_variant_builder_end(&replaced);
}
