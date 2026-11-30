#include <glib.h>

#include "snapped-window-groups.h"
#include "window-snap-keyboard-steps.h"

static const struct compositor_rectangle workspace_area = {0, 24, 1920, 1176};

enum {
    TITLE_BAR_HEIGHT = 20,
};

static struct compositor_output
create_output(void)
{
    return (struct compositor_output){
        .workspace_area               = workspace_area,
        .windows_on_visible_workspace = g_ptr_array_new_with_free_func(g_free),
    };
}

/* A window whose whole frame, title bar included, is frame. */
static void
add_window(
    struct compositor_output          *output,
    int64_t                            container_id,
    bool                               is_floating,
    const struct compositor_rectangle *frame
)
{
    struct compositor_window *window = g_new0(struct compositor_window, 1);

    *window = (struct compositor_window){
        .container_id     = container_id,
        .is_floating      = is_floating,
        .is_visible       = true,
        .title_bar_height = TITLE_BAR_HEIGHT,
        .content_x        = frame->x,
        .content_y        = frame->y + TITLE_BAR_HEIGHT,
        .content_width    = frame->width,
        .content_height   = frame->height - TITLE_BAR_HEIGHT,
    };

    g_ptr_array_add(output->windows_on_visible_workspace, window);
}

static void
add_snapped_window(
    struct compositor_output *output,
    int64_t                   container_id,
    enum window_snap_state    state
)
{
    struct compositor_rectangle area;

    window_snap_state_area(state, &workspace_area, &area);
    add_window(output, container_id, true, &area);
}

/* A tab behind another one: tiled, but not shown. */
static void
add_hidden_tab(
    struct compositor_output          *output,
    int64_t                            container_id,
    const struct compositor_rectangle *frame
)
{
    add_window(output, container_id, false, frame);

    struct compositor_window *window = g_ptr_array_index(
        output->windows_on_visible_workspace,
        output->windows_on_visible_workspace->len - 1
    );

    window->is_visible = false;
}

static int64_t
member_id(
    const struct snapped_window_group *group,
    guint                              index
)
{
    return g_array_index(group->members, struct snapped_window_group_member, index).container_id;
}

/* Finds the groups and frees the output's windows; free the result with g_ptr_array_unref(). */
static GPtrArray *
find_groups_and_free_output(
    struct compositor_output *output
)
{
    GPtrArray *groups = snapped_window_groups_find(output);

    g_ptr_array_unref(output->windows_on_visible_workspace);

    return groups;
}

static void
assert_group_count(
    struct compositor_output *output,
    guint                     expected_count
)
{
    g_autoptr(GPtrArray) groups = find_groups_and_free_output(output);

    g_assert_cmpuint(groups->len, ==, expected_count);
}

static void
test_halves_form_a_group_left_to_right(void)
{
    struct compositor_output output = create_output();

    add_snapped_window(&output, 2, WINDOW_SNAP_STATE_RIGHT_HALF);
    add_snapped_window(&output, 1, WINDOW_SNAP_STATE_LEFT_HALF);

    g_autoptr(GPtrArray) groups = find_groups_and_free_output(&output);

    g_assert_cmpuint(groups->len, ==, 1);
    g_assert_cmpint(member_id(g_ptr_array_index(groups, 0), 0), ==, 1);
    g_assert_true(snapped_window_groups_find_window(groups, 2) == g_ptr_array_index(groups, 0));
}

static void
test_quarters_and_a_half_form_one_group(void)
{
    struct compositor_output output = create_output();

    add_snapped_window(&output, 1, WINDOW_SNAP_STATE_LEFT_HALF);
    add_snapped_window(&output, 2, WINDOW_SNAP_STATE_TOP_RIGHT_QUARTER);
    add_snapped_window(&output, 3, WINDOW_SNAP_STATE_BOTTOM_RIGHT_QUARTER);

    g_autoptr(GPtrArray) groups = find_groups_and_free_output(&output);

    g_assert_cmpuint(((struct snapped_window_group *)g_ptr_array_index(groups, 0))->members->len, ==, 3);
}

static void
test_snapped_beside_free_window_forms_no_group(void)
{
    const struct compositor_rectangle free_frame = {300, 200, 800, 600};
    struct compositor_output          output     = create_output();

    add_snapped_window(&output, 1, WINDOW_SNAP_STATE_LEFT_HALF);
    add_window(&output, 2, true, &free_frame);
    assert_group_count(&output, 0);
}

static void
test_windows_on_the_same_half_form_no_group(void)
{
    struct compositor_output output = create_output();

    add_snapped_window(&output, 1, WINDOW_SNAP_STATE_LEFT_HALF);
    add_snapped_window(&output, 2, WINDOW_SNAP_STATE_LEFT_HALF);
    assert_group_count(&output, 0);
}

static void
test_shown_tiled_windows_form_a_group(void)
{
    const struct compositor_rectangle left   = {0, 24, 960, 1176};
    const struct compositor_rectangle right  = {960, 24, 960, 1176};
    struct compositor_output          output = create_output();

    add_window(&output, 1, false, &left);
    add_window(&output, 2, false, &right);
    add_hidden_tab(&output, 3, &right);
    assert_group_count(&output, 1);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/snapped-window-groups/halves",      test_halves_form_a_group_left_to_right        },
    {"/snapped-window-groups/quarters",    test_quarters_and_a_half_form_one_group       },
    {"/snapped-window-groups/beside-free", test_snapped_beside_free_window_forms_no_group},
    {"/snapped-window-groups/same-half",   test_windows_on_the_same_half_form_no_group   },
    {"/snapped-window-groups/tiled",       test_shown_tiled_windows_form_a_group         },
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
