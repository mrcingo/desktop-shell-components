#include <stdbool.h>
#include <stdlib.h>

#include <gio/gio.h>

#include "desktop-interface-settings.h"

static bool
interface_schema_is_installed(void)
{
    GSettingsSchemaSource *source = g_settings_schema_source_get_default();

    if (source == NULL) {
        return false;
    }

    g_autoptr(GSettingsSchema) schema = g_settings_schema_source_lookup(source, "org.gnome.desktop.interface", TRUE);

    return schema != NULL;
}

/* Runs only where the schema is installed; the memory backend keeps the user's real settings untouched. */
static void
test_values_are_set(void)
{
    if (!interface_schema_is_installed()) {
        g_test_skip("org.gnome.desktop.interface is not installed");
        return;
    }

    g_assert_true(desktop_interface_settings_apply(true, "Monaspace Neon 10"));

    g_autoptr(GSettings) settings     = g_settings_new("org.gnome.desktop.interface");
    g_autofree char     *color_scheme = g_settings_get_string(settings, "color-scheme");

    g_assert_cmpstr(color_scheme, ==, "prefer-dark");
}

static char *
current_font_name(void)
{
    g_autoptr(GSettings) settings = g_settings_new("org.gnome.desktop.interface");

    return g_settings_get_string(settings, "font-name");
}

/* A font chosen since this program set its own stays. */
static void
test_other_font_is_kept(void)
{
    if (!interface_schema_is_installed()) {
        g_test_skip("org.gnome.desktop.interface is not installed");
        return;
    }

    g_assert_true(desktop_interface_settings_apply(true, "Inter 11"));
    g_assert_true(desktop_interface_settings_restore_default_font_if_equal("Monaspace Neon 10"));

    g_autofree char *font = current_font_name();

    g_assert_cmpstr(font, ==, "Inter 11");
}

/* The font this program set goes back to the default. */
static void
test_written_font_is_restored(void)
{
    if (!interface_schema_is_installed()) {
        g_test_skip("org.gnome.desktop.interface is not installed");
        return;
    }

    g_assert_true(desktop_interface_settings_apply(true, "Monaspace Neon 10"));
    g_assert_true(desktop_interface_settings_restore_default_font_if_equal("Monaspace Neon 10"));

    g_autofree char *font = current_font_name();

    g_assert_cmpstr(font, !=, "Monaspace Neon 10");
}

/* Without a font name only the color scheme changes. */
static void
test_font_can_be_left_alone(void)
{
    if (!interface_schema_is_installed()) {
        g_test_skip("org.gnome.desktop.interface is not installed");
        return;
    }

    g_assert_true(desktop_interface_settings_apply(true, "Inter 11"));
    g_assert_true(desktop_interface_settings_apply(false, NULL));

    g_autofree char *font = current_font_name();

    g_assert_cmpstr(font, ==, "Inter 11");
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/desktop-interface-settings/values",          test_values_are_set          },
    {"/desktop-interface-settings/font-kept",       test_other_font_is_kept      },
    {"/desktop-interface-settings/font-restored",   test_written_font_is_restored},
    {"/desktop-interface-settings/font-left-alone", test_font_can_be_left_alone  },
};

int
main(
    int   argc,
    char *argv[]
)
{
    g_setenv("GSETTINGS_BACKEND", "memory", TRUE);
    g_test_init(&argc, &argv, NULL);

    for (size_t i = 0; i < G_N_ELEMENTS(registered_tests); i++) {
        g_test_add_func(registered_tests[i].test_path, registered_tests[i].test_function);
    }

    return g_test_run();
}
