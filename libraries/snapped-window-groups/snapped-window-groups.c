#include <stdlib.h>

#include "snapped-window-groups.h"
#include "window-snap-keyboard-steps.h"
#include "window-snap-placement.h"

/* sway rounds sizes it is given; a snapped window may differ from its area by a pixel or two. */
enum {
    SNAPPED_FRAME_TOLERANCE = 4,
};

/* Halves and quarters; a maximized window shares its screen with nobody. */
static const enum window_snap_state shared_snap_states[] = {
    WINDOW_SNAP_STATE_LEFT_HALF,
    WINDOW_SNAP_STATE_RIGHT_HALF,
    WINDOW_SNAP_STATE_TOP_LEFT_QUARTER,
    WINDOW_SNAP_STATE_TOP_RIGHT_QUARTER,
    WINDOW_SNAP_STATE_BOTTOM_LEFT_QUARTER,
    WINDOW_SNAP_STATE_BOTTOM_RIGHT_QUARTER,
};

static void
free_group(
    void *data
)
{
    struct snapped_window_group *group = data;

    g_array_unref(group->members);
    g_free(group);
}

GPtrArray *
snapped_window_groups_new(void)
{
    return g_ptr_array_new_with_free_func(free_group);
}

static struct snapped_window_group *
create_group(
    const struct compositor_rectangle *workspace_area
)
{
    struct snapped_window_group *group = g_new0(struct snapped_window_group, 1);

    group->workspace_area = *workspace_area;
    group->members        = g_array_new(FALSE, FALSE, sizeof(struct snapped_window_group_member));

    return group;
}

static bool
is_near(
    int first,
    int second
)
{
    return abs(first - second) <= SNAPPED_FRAME_TOLERANCE;
}

static bool
is_near_rectangle(
    const struct compositor_rectangle *first,
    const struct compositor_rectangle *second
)
{
    if (!is_near(first->x, second->x)) {
        return false;
    }

    if (!is_near(first->y, second->y)) {
        return false;
    }

    if (!is_near(first->width, second->width)) {
        return false;
    }

    return is_near(first->height, second->height);
}

static bool
fills_snapped_area(
    const struct compositor_rectangle *frame,
    const struct compositor_rectangle *workspace_area
)
{
    struct compositor_rectangle area;

    for (size_t i = 0; i < G_N_ELEMENTS(shared_snap_states); i++) {
        window_snap_state_area(shared_snap_states[i], workspace_area, &area);

        if (is_near_rectangle(frame, &area)) {
            return true;
        }
    }

    return false;
}

/* Frames that merely touch, or overlap by the rounding tolerance, do not cover each other. */
static bool
spans_cover(
    int first_start,
    int first_length,
    int second_start,
    int second_length
)
{
    if (first_start + first_length - SNAPPED_FRAME_TOLERANCE <= second_start) {
        return false;
    }

    return second_start + second_length - SNAPPED_FRAME_TOLERANCE > first_start;
}

static bool
frames_cover(
    const struct compositor_rectangle *first,
    const struct compositor_rectangle *second
)
{
    if (!spans_cover(first->x, first->width, second->x, second->width)) {
        return false;
    }

    return spans_cover(first->y, first->height, second->y, second->height);
}

static bool
covers_a_member(
    const struct snapped_window_group *group,
    const struct compositor_rectangle *frame
)
{
    for (guint i = 0; i < group->members->len; i++) {
        if (frames_cover(&g_array_index(group->members, struct snapped_window_group_member, i).frame, frame)) {
            return true;
        }
    }

    return false;
}

static bool
is_shown_tiled_window(
    const struct compositor_window *window
)
{
    if (window->is_floating) {
        return false;
    }

    if (window->is_fullscreen) {
        return false;
    }

    return window->is_visible;
}

static bool
is_snapped_floating_window(
    const struct compositor_window    *window,
    const struct compositor_rectangle *workspace_area
)
{
    if (!window->is_floating) {
        return false;
    }

    if (window->is_fullscreen) {
        return false;
    }

    struct compositor_rectangle frame = window_snap_frame_of(window);

    return fills_snapped_area(&frame, workspace_area);
}

static void
add_member(
    struct snapped_window_group    *group,
    const struct compositor_window *window
)
{
    struct snapped_window_group_member member = {window->container_id, window_snap_frame_of(window)};

    if (!covers_a_member(group, &member.frame)) {
        g_array_append_val(group->members, member);
    }
}

typedef bool (*window_selector)(const struct compositor_window *window, const struct compositor_rectangle *workspace_area);

static bool
select_shown_tiled_window(
    const struct compositor_window    *window,
    const struct compositor_rectangle *workspace_area
)
{
    return is_shown_tiled_window(window);
}

static int
compare_reading_order(
    const void *first_element,
    const void *second_element
)
{
    const struct snapped_window_group_member *first  = first_element;
    const struct snapped_window_group_member *second = second_element;

    if (!is_near(first->frame.y, second->frame.y)) {
        return first->frame.y < second->frame.y ? -1 : 1;
    }

    return (first->frame.x > second->frame.x) - (first->frame.x < second->frame.x);
}

static struct snapped_window_group *
collect_group(
    const GPtrArray                   *windows,
    const struct compositor_rectangle *workspace_area,
    window_selector                    is_member
)
{
    struct snapped_window_group *group = create_group(workspace_area);

    for (guint i = 0; i < windows->len; i++) {
        const struct compositor_window *window = g_ptr_array_index(windows, i);

        if (is_member(window, workspace_area)) {
            add_member(group, window);
        }
    }

    g_array_sort(group->members, compare_reading_order);

    return group;
}

/* Takes ownership of group. */
static void
keep_if_shared(
    GPtrArray                   *groups,
    struct snapped_window_group *group
)
{
    if (group->members->len < 2) {
        free_group(group);
        return;
    }

    g_ptr_array_add(groups, group);
}

static void
find_groups_on_output(
    const struct compositor_output *output,
    GPtrArray                      *groups
)
{
    const GPtrArray *windows = output->windows_on_visible_workspace;

    keep_if_shared(groups, collect_group(windows, &output->workspace_area, select_shown_tiled_window));
    keep_if_shared(groups, collect_group(windows, &output->workspace_area, is_snapped_floating_window));
}

void
snapped_window_groups_find_floating_on_workspace(
    const GPtrArray                   *windows,
    const struct compositor_rectangle *workspace_area,
    GPtrArray                         *groups
)
{
    keep_if_shared(groups, collect_group(windows, workspace_area, is_snapped_floating_window));
}

GPtrArray *
snapped_window_groups_find(
    const struct compositor_output *output
)
{
    GPtrArray *groups = snapped_window_groups_new();

    find_groups_on_output(output, groups);

    return groups;
}

void
snapped_window_groups_find_on_every_output(
    const struct compositor_window_tree *tree,
    GPtrArray                           *groups
)
{
    for (guint i = 0; i < tree->outputs->len; i++) {
        find_groups_on_output(g_ptr_array_index(tree->outputs, i), groups);
    }
}

static bool
group_holds_window(
    const struct snapped_window_group *group,
    int64_t                            container_id
)
{
    for (guint i = 0; i < group->members->len; i++) {
        if (g_array_index(group->members, struct snapped_window_group_member, i).container_id == container_id) {
            return true;
        }
    }

    return false;
}

const struct snapped_window_group *
snapped_window_groups_find_window(
    GPtrArray *groups,
    int64_t    container_id
)
{
    for (guint i = 0; i < groups->len; i++) {
        if (group_holds_window(g_ptr_array_index(groups, i), container_id)) {
            return g_ptr_array_index(groups, i);
        }
    }

    return NULL;
}
