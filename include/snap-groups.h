#ifndef SNAPPED_WINDOW_GROUPS_H
#define SNAPPED_WINDOW_GROUPS_H

#include <glib.h>

#include "tree.h"

/** Windows that share a screen side by side.
 *
 * The Alt+Tab switcher shows them as one entry, as Windows does with snap
 * groups: on a monitor's visible workspace, either the tiled windows that
 * are shown (not hidden in tabs), or floating windows each snapped to a
 * half or a quarter without covering one another. A group has at least two
 * windows.
 */

struct snapped_window_group_member {
    int64_t                     container_id;
    struct compositor_rectangle frame; // title bar, borders and content, in layout pixels
};

struct snapped_window_group {
    struct compositor_rectangle workspace_area;
    GArray                     *members; // struct snapped_window_group_member, top to bottom, then left to right
};

/** Finds the groups on an output's visible workspace.
 *
 * \param output the output
 * \return the groups; free with g_ptr_array_unref()
 */
GPtrArray *snapped_window_groups_find(const struct compositor_output *output);

/** Finds the groups on every output.
 *
 * \param tree   the compositor's window tree
 * \param groups receives the groups of every output with a visible workspace
 */
void snapped_window_groups_find_on_every_output(const struct compositor_window_tree *tree, GPtrArray *groups);

/** Finds the floating windows snapped side by side on one workspace.
 *
 * \param windows        the windows, which all belong to one workspace, shown or hidden
 * \param workspace_area the workspace's area
 * \param groups         receives the group, if there is one
 */
void snapped_window_groups_find_floating_on_workspace(
    const GPtrArray                   *windows,
    const struct compositor_rectangle *workspace_area,
    GPtrArray                         *groups
);

/** Creates an empty array for the two functions above.
 *
 * \return the array, which frees its groups with it
 */
GPtrArray *snapped_window_groups_new(void);

/** Finds the group holding a window.
 *
 * \param groups       the groups
 * \param container_id the window's container ID
 * \return the group, or NULL
 */
const struct snapped_window_group *snapped_window_groups_find_window(GPtrArray *groups, int64_t container_id);

#endif
