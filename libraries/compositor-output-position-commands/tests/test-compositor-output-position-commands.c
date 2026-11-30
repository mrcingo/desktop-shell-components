#include <glib.h>

#include "compositor-output-position-commands.h"

static const char current_reply
    [] = "[{\"name\": \"eDP-1\", \"active\": true, \"rect\": {\"x\": 0, \"y\": 0, \"width\": 1920, \"height\": 1200}},"
         " {\"name\": \"HDMI-A-1\", \"active\": true, \"rect\": {\"x\": 1920, \"y\": 0, \"width\": 1920, \"height\": 1080}}]";

static struct compositor_output_list *
parse_current_outputs(void)
{
    g_autoptr(JsonNode) reply = json_from_string(current_reply, NULL);

    return compositor_output_list_from_reply(reply);
}

static void
test_only_moved_monitors_get_commands(void)
{
    struct compositor_output_list *current = parse_current_outputs();
    struct compositor_output_list *wanted  = compositor_output_list_copy(current);

    wanted->outputs[1].y = 120;

    g_autofree char *commands = compositor_output_position_commands_build(wanted, current);

    g_assert_cmpstr(commands, ==, "output HDMI-A-1 position 1920 120");
    compositor_output_list_destroy(current);
    compositor_output_list_destroy(wanted);
}

static struct compositor_output_list *
swap_monitors(
    const struct compositor_output_list *current
)
{
    struct compositor_output_list *wanted = compositor_output_list_copy(current);

    wanted->outputs[0].x = 1920;
    wanted->outputs[1].x = 0;

    return wanted;
}

static void
test_swapped_monitors_get_both_commands(void)
{
    struct compositor_output_list *current = parse_current_outputs();
    struct compositor_output_list *wanted  = swap_monitors(current);

    g_autofree char *commands = compositor_output_position_commands_build(wanted, current);

    g_assert_cmpstr(commands, ==, "output eDP-1 position 1920 0; output HDMI-A-1 position 0 0");
    compositor_output_list_destroy(current);
    compositor_output_list_destroy(wanted);
}

static void
test_nothing_to_move_gives_no_commands(void)
{
    struct compositor_output_list *current = parse_current_outputs();
    struct compositor_output_list  empty   = {0};

    g_assert_null(compositor_output_position_commands_build(current, current));
    g_assert_null(compositor_output_position_commands_build(current, &empty));
    compositor_output_list_destroy(current);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/compositor-output-position-commands/moved-only",      test_only_moved_monitors_get_commands  },
    {"/compositor-output-position-commands/swapped",         test_swapped_monitors_get_both_commands},
    {"/compositor-output-position-commands/nothing-to-move", test_nothing_to_move_gives_no_commands },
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
