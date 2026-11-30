#ifndef SNAPPED_WINDOW_GROUPS_H
#define SNAPPED_WINDOW_GROUPS_H

#include <glib.h>

#include "compositor-window-tree.h"

/*
 * Windows that share a screen side by side, which the Alt+Tab switcher
 * shows as one entry, as Windows does with snap groups: on a monitor's
 * visible workspace, either the tiled windows that are shown (not hidden
 * in tabs), or floating windows each snapped to a half or a quarter
 * without covering one another. A group has at least two windows.
 */

struct snapped_window_group_member {
    int64_t                     container_id;
    struct compositor_rectangle frame; // title bar, borders and content, in layout pixels
};

struct snapped_window_group {
    struct compositor_rectangle workspace_area;
    GArray                     *members; // struct snapped_window_group_member, top to bottom, then left to right
};

/* The groups on output's visible workspace. Free with g_ptr_array_unref(). */
GPtrArray *snapped_window_groups_find(const struct compositor_output *output);

/* Adds the groups of every output with a visible workspace to groups. */
void snapped_window_groups_find_on_every_output(const struct compositor_window_tree *tree, GPtrArray *groups);

/*
 * Adds the group of floating windows snapped side by side among windows,
 * which all belong to one workspace, shown or hidden.
 */
void snapped_window_groups_find_floating_on_workspace(
    const GPtrArray                   *windows,
    const struct compositor_rectangle *workspace_area,
    GPtrArray                         *groups
);

/* An empty array for the two functions above, freeing its groups with it. */
GPtrArray *snapped_window_groups_new(void);

/* The group holding the window, or NULL. */
const struct snapped_window_group *snapped_window_groups_find_window(GPtrArray *groups, int64_t container_id);

#endif
