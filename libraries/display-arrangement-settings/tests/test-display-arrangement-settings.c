#include <glib.h>
#include <glib/gstdio.h>

#include "display-arrangement-settings.h"

static char *
write_settings_file(
    const char *text
)
{
    char *path = NULL;
    int   file = g_file_open_tmp("display-arrangement-XXXXXX.ini", &path, NULL);

    g_close(file, NULL);
    g_assert_true(g_file_set_contents(path, text, -1, NULL));

    return path;
}

static void
test_settings_are_read(void)
{
    g_autofree char *path = write_settings_file(
        "[keeper]\nrestore-locked-arrangements = false\n[editor]\nsnap-distance = 30\n"
    );

    struct display_arrangement_settings *settings = display_arrangement_settings_load(path);

    g_assert_false(settings->restores_locked_arrangements);
    g_assert_cmpint(settings->snap_distance, ==, 30);
    g_assert_true(settings->follows_sway_bar);
    display_arrangement_settings_destroy(settings);
    g_remove(path);
}

static struct display_arrangement_settings *
load_expecting_two_warnings(
    const char *path
)
{
    g_test_expect_message("program-configuration-file", G_LOG_LEVEL_WARNING, "*snap-distance must be*");
    g_test_expect_message("program-configuration-file", G_LOG_LEVEL_WARNING, "*snap-distanse*");

    struct display_arrangement_settings *settings = display_arrangement_settings_load(path);

    g_test_assert_expected_messages();

    return settings;
}

static void
test_mistakes_warn_and_keep_defaults(void)
{
    g_autofree char *path = write_settings_file("[editor]\nsnap-distance = 9999\nsnap-distanse = 3\n");

    struct display_arrangement_settings *settings = load_expecting_two_warnings(path);

    g_assert_cmpint(settings->snap_distance, ==, 16);
    g_assert_true(settings->restores_locked_arrangements);
    display_arrangement_settings_destroy(settings);
    g_remove(path);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/display-arrangement-settings/read",     test_settings_are_read              },
    {"/display-arrangement-settings/mistakes", test_mistakes_warn_and_keep_defaults},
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
