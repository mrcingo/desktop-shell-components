#include <glib.h>

#include "window-snap-keyboard-steps.h"
#include "window-tab-strip-grouping.h"

static const struct compositor_rectangle workspace_area = {0, 24, 1920, 1176};
static const struct compositor_rectangle free_frame     = {300, 300, 640, 480};

/* One output showing workspace "1"; windows on other workspaces are hidden. */
struct test_tree {
    struct compositor_window_tree tree;
    struct compositor_output      output;
    struct window_tab_strip      *strip; // arranged by the test, freed with the tree
};

static void
create_tree(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    *test_tree = (struct test_tree){
        .tree   = {.outputs = g_ptr_array_new(),     .all_windows = g_ptr_array_new_with_free_func(g_free)},
        .output = {.workspace_area = workspace_area, .windows_on_visible_workspace = g_ptr_array_new()    },
    };

    g_ptr_array_add(test_tree->tree.outputs, &test_tree->output);
}

static void
free_tree(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    window_tab_strip_grouping_destroy(test_tree->strip);
    g_ptr_array_unref(test_tree->tree.outputs);
    g_ptr_array_unref(test_tree->tree.all_windows);
    g_ptr_array_unref(test_tree->output.windows_on_visible_workspace);
}

static void
add_window(
    struct test_tree                  *test_tree,
    int64_t                            container_id,
    const char                        *workspace_name,
    bool                               is_floating,
    const struct compositor_rectangle *frame
)
{
    struct compositor_window *window = g_new0(struct compositor_window, 1);

    *window = (struct compositor_window){
        .container_id   = container_id,
        .workspace_name = (char *)workspace_name,
        .workspace_area = workspace_area,
        .is_floating    = is_floating,
        .is_visible     = g_strcmp0(workspace_name, "1") == 0,
        .content_x      = frame->x,
        .content_y      = frame->y,
        .content_width  = frame->width,
        .content_height = frame->height,
    };

    g_ptr_array_add(test_tree->tree.all_windows, window);

    if (window->is_visible) {
        g_ptr_array_add(test_tree->output.windows_on_visible_workspace, window);
    }
}

static void
add_snapped_window(
    struct test_tree      *test_tree,
    int64_t                container_id,
    const char            *workspace_name,
    enum window_snap_state state
)
{
    struct compositor_rectangle area;

    window_snap_state_area(state, &workspace_area, &area);
    add_window(test_tree, container_id, workspace_name, true, &area);
}

static const struct window_tab_group *
group_at(
    struct window_tab_strip *strip,
    guint                    workspace_index,
    guint                    group_index
)
{
    const struct window_tab_workspace *workspace = g_ptr_array_index(
        window_tab_strip_grouping_get_workspaces(strip),
        workspace_index
    );

    return g_ptr_array_index(workspace->groups, group_index);
}

static guint
group_count(
    struct window_tab_strip *strip,
    guint                    workspace_index
)
{
    const struct window_tab_workspace *workspace = g_ptr_array_index(
        window_tab_strip_grouping_get_workspaces(strip),
        workspace_index
    );

    return workspace->groups->len;
}

static void
arrange(
    struct test_tree *test_tree,
    bool              lists_every_workspace
)
{
    const struct compositor_output *output = lists_every_workspace ? NULL : &test_tree->output;

    test_tree->strip = window_tab_strip_grouping_arrange(&test_tree->tree, output);
}

static void
assert_group(
    struct test_tree           *test_tree,
    guint                       workspace_index,
    guint                       group_index,
    enum window_tab_arrangement arrangement,
    guint                       window_count
)
{
    const struct window_tab_group *group = group_at(test_tree->strip, workspace_index, group_index);

    g_assert_cmpint(group->arrangement, ==, arrangement);
    g_assert_cmpuint(group->windows->len, ==, window_count);
}

static void
assert_workspace(
    struct test_tree *test_tree,
    guint             workspace_index,
    bool              is_shown
)
{
    GPtrArray                         *workspaces = window_tab_strip_grouping_get_workspaces(test_tree->strip);
    const struct window_tab_workspace *workspace  = g_ptr_array_index(workspaces, workspace_index);

    g_assert_cmpint(workspace->is_shown, ==, is_shown);
}

static guint
workspace_count(
    struct test_tree *test_tree
)
{
    return window_tab_strip_grouping_get_workspaces(test_tree->strip)->len;
}

static void
test_tiled_windows_of_a_workspace_form_one_group(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    add_window(test_tree, 1, "1", false, &workspace_area);
    add_window(test_tree, 2, "1", false, &workspace_area);
    add_window(test_tree, 3, "1", true, &free_frame);
    arrange(test_tree, false);

    g_assert_cmpuint(group_count(test_tree->strip, 0), ==, 2);
    assert_group(test_tree, 0, 0, WINDOW_TAB_ARRANGEMENT_TILED_TOGETHER, 2);
    assert_group(test_tree, 0, 1, WINDOW_TAB_ARRANGEMENT_FLOATING_ALONE, 1);
}

static void
test_a_lone_tiled_window_is_alone(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    add_window(test_tree, 1, "1", false, &workspace_area);
    arrange(test_tree, false);

    assert_group(test_tree, 0, 0, WINDOW_TAB_ARRANGEMENT_TILED_ALONE, 1);
}

static void
test_snapped_floating_windows_form_one_group(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    add_snapped_window(test_tree, 1, "1", WINDOW_SNAP_STATE_LEFT_HALF);
    add_window(test_tree, 2, "1", true, &free_frame);
    add_snapped_window(test_tree, 3, "1", WINDOW_SNAP_STATE_RIGHT_HALF);
    arrange(test_tree, false);

    g_assert_cmpuint(group_count(test_tree->strip, 0), ==, 2);
    assert_group(test_tree, 0, 0, WINDOW_TAB_ARRANGEMENT_SNAPPED_TOGETHER, 2);
    assert_group(test_tree, 0, 1, WINDOW_TAB_ARRANGEMENT_FLOATING_ALONE, 1);
}

static void
test_every_workspace_is_listed_without_an_output(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    add_window(test_tree, 1, "1", false, &workspace_area);
    add_window(test_tree, 2, "2", false, &workspace_area);
    add_window(test_tree, 3, "2", false, &workspace_area);
    arrange(test_tree, true);

    g_assert_cmpuint(workspace_count(test_tree), ==, 2);
    assert_workspace(test_tree, 0, true);
    assert_workspace(test_tree, 1, false);
}

static void
test_hidden_tiled_windows_still_form_a_group(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    add_window(test_tree, 1, "2", false, &workspace_area);
    add_window(test_tree, 2, "2", false, &workspace_area);
    arrange(test_tree, true);

    assert_group(test_tree, 0, 0, WINDOW_TAB_ARRANGEMENT_TILED_TOGETHER, 2);
}

static void
test_snapped_windows_on_a_hidden_workspace_form_one_group(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    add_snapped_window(test_tree, 1, "2", WINDOW_SNAP_STATE_LEFT_HALF);
    add_snapped_window(test_tree, 2, "2", WINDOW_SNAP_STATE_RIGHT_HALF);
    arrange(test_tree, true);

    assert_workspace(test_tree, 0, false);
    assert_group(test_tree, 0, 0, WINDOW_TAB_ARRANGEMENT_SNAPPED_TOGETHER, 2);
}

static void
test_an_output_lists_only_its_workspace(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    add_window(test_tree, 1, "1", false, &workspace_area);
    add_window(test_tree, 2, "2", false, &workspace_area);
    arrange(test_tree, false);

    g_assert_cmpuint(workspace_count(test_tree), ==, 1);
}

/* A window opened later stays after an earlier one, wherever sway puts it. */
static void
test_windows_are_listed_in_opening_order(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    add_window(test_tree, 7, "1", false, &workspace_area);
    add_window(test_tree, 3, "2", true, &free_frame);
    add_window(test_tree, 5, "1", false, &workspace_area);

    test_tree->strip = window_tab_strip_grouping_list_as_opened(&test_tree->tree, NULL);

    assert_group(test_tree, 0, 0, WINDOW_TAB_ARRANGEMENT_AS_OPENED, 3);
    g_assert_cmpint(
        ((struct compositor_window *)g_ptr_array_index(group_at(test_tree->strip, 0, 0)->windows, 0))->container_id,
        ==,
        3
    );
    g_assert_cmpint(
        ((struct compositor_window *)g_ptr_array_index(group_at(test_tree->strip, 0, 0)->windows, 2))->container_id,
        ==,
        7
    );
}

static void
test_no_windows_give_no_workspaces(
    struct test_tree *test_tree,
    const void       *unused_test_data
)
{
    arrange(test_tree, true);

    g_assert_cmpuint(workspace_count(test_tree), ==, 0);
}

typedef void (*tree_test_function)(struct test_tree *test_tree, const void *unused_test_data);

static const struct {
    const char        *test_path;
    tree_test_function test_function;
} registered_tests[] = {
    {"/window-tab-strip-grouping/tiled-windows-of-a-workspace-form-one-group",
     test_tiled_windows_of_a_workspace_form_one_group                                                                               },
    {"/window-tab-strip-grouping/a-lone-tiled-window-is-alone",                         test_a_lone_tiled_window_is_alone           },
    {"/window-tab-strip-grouping/snapped-floating-windows-form-one-group",              test_snapped_floating_windows_form_one_group},
    {"/window-tab-strip-grouping/every-workspace-is-listed-without-an-output",
     test_every_workspace_is_listed_without_an_output                                                                               },
    {"/window-tab-strip-grouping/hidden-tiled-windows-still-form-a-group",              test_hidden_tiled_windows_still_form_a_group},
    {"/window-tab-strip-grouping/snapped-windows-on-a-hidden-workspace-form-one-group",
     test_snapped_windows_on_a_hidden_workspace_form_one_group                                                                      },
    {"/window-tab-strip-grouping/an-output-lists-only-its-workspace",                   test_an_output_lists_only_its_workspace     },
    {"/window-tab-strip-grouping/windows-are-listed-in-opening-order",                  test_windows_are_listed_in_opening_order    },
    {"/window-tab-strip-grouping/no-windows-give-no-workspaces",                        test_no_windows_give_no_workspaces          },
};

int
main(
    int   argc,
    char *argv[]
)
{
    g_test_init(&argc, &argv, NULL);

    for (size_t i = 0; i < G_N_ELEMENTS(registered_tests); i++) {
        g_test_add(
            registered_tests[i].test_path,
            struct test_tree,
            NULL,
            create_tree,
            registered_tests[i].test_function,
            free_tree
        );
    }

    return g_test_run();
}
