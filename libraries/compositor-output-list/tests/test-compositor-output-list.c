#include <glib.h>

#include "compositor-output-list.h"

static const char laptop_and_monitor_reply
    [] = "[{\"name\": \"eDP-1\", \"make\": \"AU Optronics\", \"model\": \"0xE3AC\", \"serial\": \"Unknown\", \"active\": true,"
         " \"rect\": {\"x\": 0, \"y\": 0, \"width\": 1920, \"height\": 1200},"
         " \"current_mode\": {\"width\": 1920, \"height\": 1200}},"
         " {\"name\": \"HDMI-A-1\", \"make\": \"BNQ\", \"model\": \"BenQ GW2480L\", \"serial\": \"ET1234\", \"active\": true,"
         " \"rect\": {\"x\": 1920, \"y\": 0, \"width\": 1280, \"height\": 720},"
         " \"current_mode\": {\"width\": 1920, \"height\": 1080}},"
         " {\"name\": \"DP-2\", \"make\": \"Dell\", \"model\": \"U2720Q\", \"serial\": \"X\", \"active\": false,"
         " \"rect\": {\"x\": 0, \"y\": 0, \"width\": 0, \"height\": 0}}]";

static const char twin_monitors_reply[] = "[{\"name\": \"DP-1\", \"make\": \"Acme\", \"model\": \"Screen\", \"active\": true,"
                                          " \"rect\": {\"x\": 0, \"y\": 0, \"width\": 800, \"height\": 600}},"
                                          " {\"name\": \"DP-2\", \"make\": \"Acme\", \"model\": \"Screen\", \"active\": true,"
                                          " \"rect\": {\"x\": 800, \"y\": 0, \"width\": 800, \"height\": 600}}]";

static const char unsafe_reply
    [] = "[{\"name\": \"DP-1; exit\", \"active\": true, \"rect\": {\"x\": 0, \"y\": 0, \"width\": 800, \"height\": 600}},"
         " {\"name\": \"DP-3\", \"active\": true, \"rect\": {\"x\": 0, \"y\": 0, \"width\": -5, \"height\": 600}},"
         " {\"name\": \"DP-4\", \"active\": \"yes\", \"rect\": {\"x\": 0, \"y\": 0, \"width\": 800, \"height\": 600}},"
         " {\"name\": 7, \"active\": true}, 42, null]";

static struct compositor_output_list *
parse_reply(
    const char *reply_text
)
{
    g_autoptr(JsonNode) reply = json_from_string(reply_text, NULL);

    g_assert_nonnull(reply);

    return compositor_output_list_from_reply(reply);
}

static void
assert_external_monitor(
    const struct compositor_listed_output *monitor
)
{
    g_assert_cmpstr(monitor->identity, ==, "BNQ BenQ GW2480L ET1234");
    g_assert_cmpstr(monitor->display_name, ==, "BenQ GW2480L");
    g_assert_cmpint(monitor->x + monitor->width + monitor->mode_height, ==, 1920 + 1280 + 1080);
}

static void
test_switched_on_outputs_are_read(void)
{
    struct compositor_output_list *list = parse_reply(laptop_and_monitor_reply);

    g_assert_cmpuint(list->count, ==, 2);
    g_assert_cmpstr(list->outputs[0].display_name, ==, "Built-in screen");
    assert_external_monitor(compositor_output_list_find_connector(list, "HDMI-A-1"));
    compositor_output_list_destroy(list);
}

static void
test_twin_monitors_get_unique_identities(void)
{
    struct compositor_output_list *list = parse_reply(twin_monitors_reply);

    g_assert_cmpstr(list->outputs[0].identity, ==, "Acme Screen Unknown on DP-1");
    g_assert_cmpstr(list->outputs[1].identity, ==, "Acme Screen Unknown on DP-2");
    g_assert_nonnull(compositor_output_list_find_identity(list, "Acme Screen Unknown on DP-2"));
    g_assert_cmpint(list->outputs[1].mode_width, ==, 800);
    compositor_output_list_destroy(list);
}

static void
test_unsafe_and_malformed_entries_are_skipped(void)
{
    struct compositor_output_list *list       = parse_reply(unsafe_reply);
    struct compositor_output_list *not_a_list = parse_reply("{\"error\": true}");

    g_assert_cmpuint(list->count, ==, 0);
    g_assert_cmpuint(not_a_list->count, ==, 0);
    compositor_output_list_destroy(list);
    compositor_output_list_destroy(not_a_list);
}

static void
assert_moved_copy_differs(
    const struct compositor_output_list *list,
    struct compositor_output_list       *copy
)
{
    copy->outputs[1].y = 120;

    g_assert_false(compositor_output_list_equal(list, copy));
    g_assert_false(compositor_output_list_equal(list, NULL));
}

static void
test_copies_compare_equal_until_moved(void)
{
    struct compositor_output_list *list = parse_reply(laptop_and_monitor_reply);
    struct compositor_output_list *copy = compositor_output_list_copy(list);

    g_assert_true(compositor_output_list_equal(list, copy));
    assert_moved_copy_differs(list, copy);
    compositor_output_list_destroy(list);
    compositor_output_list_destroy(copy);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/compositor-output-list/switched-on-outputs", test_switched_on_outputs_are_read            },
    {"/compositor-output-list/twin-monitors",       test_twin_monitors_get_unique_identities     },
    {"/compositor-output-list/unsafe-entries",      test_unsafe_and_malformed_entries_are_skipped},
    {"/compositor-output-list/copies-and-equality", test_copies_compare_equal_until_moved        },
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
