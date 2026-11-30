#include <sys/stat.h>

#include <glib.h>
#include <glib/gstdio.h>

#include "saved-display-arrangements.h"

static const char laptop_and_monitor_reply
    [] = "[{\"name\": \"eDP-1\", \"make\": \"AU Optronics\", \"model\": \"0xE3AC\", \"active\": true,"
         " \"rect\": {\"x\": 0, \"y\": 0, \"width\": 1920, \"height\": 1200}},"
         " {\"name\": \"HDMI-A-1\", \"make\": \"BNQ\", \"model\": \"BenQ [GW]=2480L\", \"serial\": \"ET1\", \"active\": true,"
         " \"rect\": {\"x\": 1920, \"y\": 120, \"width\": 1920, \"height\": 1080}}]";

static const char same_monitors_other_port_reply
    [] = "[{\"name\": \"DP-3\", \"make\": \"BNQ\", \"model\": \"BenQ [GW]=2480L\", \"serial\": \"ET1\", \"active\": true,"
         " \"rect\": {\"x\": 0, \"y\": 0, \"width\": 1920, \"height\": 1080}},"
         " {\"name\": \"eDP-1\", \"make\": \"AU Optronics\", \"model\": \"0xE3AC\", \"active\": true,"
         " \"rect\": {\"x\": 1920, \"y\": 0, \"width\": 1920, \"height\": 1200}}]";

static struct compositor_output_list *
parse_reply(
    const char *reply_text
)
{
    g_autoptr(JsonNode) reply = json_from_string(reply_text, NULL);

    return compositor_output_list_from_reply(reply);
}

static char *
create_store_path(
    char **folder
)
{
    *folder = g_dir_make_tmp("saved-display-arrangements-XXXXXX", NULL);

    return g_build_filename(*folder, "nested", "saved.ini", NULL);
}

static void
remove_store(
    char *folder,
    char *path
)
{
    g_autofree char *nested_folder = g_path_get_dirname(path);

    g_remove(path);
    g_rmdir(nested_folder);
    g_rmdir(folder);
}

static void
lock_and_save(
    const char                          *path,
    const struct compositor_output_list *outputs
)
{
    struct saved_display_arrangements *arrangements = saved_display_arrangements_load(path);

    saved_display_arrangements_lock(arrangements, outputs);
    g_assert_true(saved_display_arrangements_save(arrangements, NULL));
    saved_display_arrangements_destroy(arrangements);
}

static void
assert_owner_only(
    const char *path
)
{
    GStatBuf status = {0};

    g_assert_cmpint(g_stat(path, &status), ==, 0);
    g_assert_cmpint(status.st_mode & 0777, ==, 0600);
}

static void
assert_place(
    const struct compositor_output_list *layout,
    const char                          *connector_name,
    int                                  expected_x,
    int                                  expected_y
)
{
    const struct compositor_listed_output *output = compositor_output_list_find_connector(layout, connector_name);

    g_assert_cmpint(output->x, ==, expected_x);
    g_assert_cmpint(output->y, ==, expected_y);
}

/* The monitor, now on DP-3, keeps its place to the right of the laptop. */
static void
assert_restored_layout(
    const struct compositor_output_list *layout
)
{
    g_assert_nonnull(layout);
    assert_place(layout, "DP-3", 1920, 120);
    assert_place(layout, "eDP-1", 0, 0);
}

static void
assert_restored_on_other_port(
    const char *path
)
{
    struct saved_display_arrangements *arrangements = saved_display_arrangements_load(path);
    struct compositor_output_list     *outputs      = parse_reply(same_monitors_other_port_reply);
    struct compositor_output_list     *layout       = saved_display_arrangements_build_locked_layout(arrangements, outputs);

    assert_restored_layout(layout);
    compositor_output_list_destroy(layout);
    compositor_output_list_destroy(outputs);
    saved_display_arrangements_destroy(arrangements);
}

static void
lock_save_and_check(
    const char *path
)
{
    struct compositor_output_list *outputs = parse_reply(laptop_and_monitor_reply);

    lock_and_save(path, outputs);
    assert_owner_only(path);
    assert_restored_on_other_port(path);
    compositor_output_list_destroy(outputs);
}

static void
test_locked_arrangement_comes_back_on_any_port(void)
{
    g_autofree char *folder = NULL;
    g_autofree char *path   = create_store_path(&folder);

    lock_save_and_check(path);
    remove_store(folder, path);
}

static void
assert_lock_then_unlock(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs
)
{
    g_assert_false(saved_display_arrangements_is_locked(arrangements, outputs));
    saved_display_arrangements_lock(arrangements, outputs);
    g_assert_true(saved_display_arrangements_is_locked(arrangements, outputs));
    saved_display_arrangements_unlock(arrangements, outputs);
    g_assert_null(saved_display_arrangements_build_locked_layout(arrangements, outputs));
}

static void
assert_remembered_without_lock(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs
)
{
    saved_display_arrangements_remember(arrangements, outputs);
    g_assert_false(saved_display_arrangements_is_locked(arrangements, outputs));
    g_assert_null(saved_display_arrangements_build_locked_layout(arrangements, outputs));

    struct compositor_output_list *layout = saved_display_arrangements_build_remembered_layout(arrangements, outputs);

    assert_place(layout, "HDMI-A-1", 1920, 120);
    compositor_output_list_destroy(layout);
}

/* An arrangement made but never locked still comes back for those who want it. */
static void
test_made_arrangement_is_remembered(void)
{
    struct saved_display_arrangements *arrangements = saved_display_arrangements_load("/nonexistent/saved.ini");
    struct compositor_output_list     *outputs      = parse_reply(laptop_and_monitor_reply);

    assert_remembered_without_lock(arrangements, outputs);
    compositor_output_list_destroy(outputs);
    saved_display_arrangements_destroy(arrangements);
}

static void
test_unlocked_arrangement_is_not_restored(void)
{
    struct saved_display_arrangements *arrangements = saved_display_arrangements_load("/nonexistent/saved.ini");
    struct compositor_output_list     *outputs      = parse_reply(laptop_and_monitor_reply);

    assert_lock_then_unlock(arrangements, outputs);
    compositor_output_list_destroy(outputs);
    saved_display_arrangements_destroy(arrangements);
}

static void
write_store_text(
    const char *path,
    const char *text
)
{
    g_autofree char *nested_folder = g_path_get_dirname(path);

    g_mkdir(nested_folder, 0700);
    g_assert_true(g_file_set_contents(path, text, -1, NULL));
}

static void
assert_damaged_places_ignored(
    const char *path
)
{
    struct saved_display_arrangements *arrangements = saved_display_arrangements_load(path);
    struct compositor_output_list     *outputs      = parse_reply(
        "[{\"name\": \"eDP-1\", \"make\": \"AU Optronics\", \"model\": \"0xE3AC\","
        " \"active\": true, \"rect\": {\"x\": 0, \"y\": 0, \"width\": 9, \"height\": 9}}]"
    );

    g_assert_true(saved_display_arrangements_is_locked(arrangements, outputs));
    g_assert_null(saved_display_arrangements_build_locked_layout(arrangements, outputs));
    compositor_output_list_destroy(outputs);
    saved_display_arrangements_destroy(arrangements);
}

static void
test_damaged_places_are_ignored(void)
{
    g_autofree char *folder = NULL;
    g_autofree char *path   = create_store_path(&folder);

    write_store_text(path, "[AU Optronics 0xE3AC Unknown]\nlocked=true\nAU Optronics 0xE3AC Unknown=99999999;0\n");
    assert_damaged_places_ignored(path);
    remove_store(folder, path);
}

static void
assert_load_warns(
    const char *path
)
{
    g_test_expect_message(NULL, G_LOG_LEVEL_WARNING, "*locked monitor arrangements are ignored*");

    struct saved_display_arrangements *arrangements = saved_display_arrangements_load(path);

    g_test_assert_expected_messages();
    saved_display_arrangements_destroy(arrangements);
}

static void
test_unreadable_file_warns_and_reads_empty(void)
{
    g_autofree char *folder = NULL;
    g_autofree char *path   = create_store_path(&folder);

    write_store_text(path, "this is not [ an INI file\n");
    assert_load_warns(path);
    remove_store(folder, path);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/saved-display-arrangements/restored-on-any-port", test_locked_arrangement_comes_back_on_any_port},
    {"/saved-display-arrangements/unlocked",             test_unlocked_arrangement_is_not_restored     },
    {"/saved-display-arrangements/remembered",           test_made_arrangement_is_remembered           },
    {"/saved-display-arrangements/damaged-places",       test_damaged_places_are_ignored               },
    {"/saved-display-arrangements/unreadable-file",      test_unreadable_file_warns_and_reads_empty    },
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
