#ifndef WINDOW_TAB_STRIP_GROUPING_H
#define WINDOW_TAB_STRIP_GROUPING_H

#include <stdbool.h>

#include <glib.h>

#include "tree.h"
#include "snap-groups.h"

/** Windows sorted into tabs as a browser shows them.
 *
 * Per workspace, the windows that share the screen form one group of tabs,
 * and every other window is a tab of its own. Tiled windows of a workspace
 * share its screen; floating windows share it when each is snapped to a half
 * or a quarter.
 */

enum window_tab_arrangement {
    WINDOW_TAB_ARRANGEMENT_TILED_TOGETHER,   // two or more tiled windows of one workspace
    WINDOW_TAB_ARRANGEMENT_SNAPPED_TOGETHER, // floating windows snapped side by side
    WINDOW_TAB_ARRANGEMENT_TILED_ALONE,      // the only tiled window of its workspace
    WINDOW_TAB_ARRANGEMENT_FLOATING_ALONE,   // a floating window not snapped beside another
    WINDOW_TAB_ARRANGEMENT_AS_OPENED,        // every window, in the order it was opened
};

struct window_tab_group {
    enum window_tab_arrangement        arrangement;
    const struct snapped_window_group *snapped_group; // NULL unless SNAPPED_TOGETHER
    GPtrArray                         *windows;       // const struct compositor_window *, borrowed, in tree order
};

struct window_tab_workspace {
    const char *workspace_name; // borrowed from the tree
    bool        is_shown;       // the visible workspace of a monitor
    GPtrArray  *groups;         // struct window_tab_group
};

struct window_tab_strip;

/** Which kind of window a strip lists. */
enum window_tab_strip_listing {
    WINDOW_TAB_STRIP_LISTS_EVERY_WINDOW,
    WINDOW_TAB_STRIP_LISTS_UNTITLED_WINDOWS,   // leaves out windows whose title bar is on screen, as it names them
    WINDOW_TAB_STRIP_LISTS_FULLSCREEN_WINDOWS, // only fullscreen windows, which have no title bar
};

/** Which windows a strip lists. */
struct window_tab_strip_selection {
    const struct compositor_output *output;  // its visible workspace; NULL for every workspace
    enum window_tab_strip_listing   listing; // which kind of window
};

/** Sorts the selected windows into groups of tabs.
 *
 * \param tree      the window tree; borrowed, must outlive the strip
 * \param selection which windows to list
 * \return the strip; free it with window_tab_strip_grouping_destroy()
 */
struct window_tab_strip *window_tab_strip_grouping_arrange(
    const struct compositor_window_tree     *tree,
    const struct window_tab_strip_selection *selection
);

/** Lists the selected windows in the order they were opened.
 *
 * That order never changes as windows are focused, tiled, snapped or moved.
 * The strip has one unnamed workspace entry with one AS_OPENED group. sway
 * numbers windows as it creates them, so their container IDs give that
 * order.
 *
 * \param tree      the window tree; borrowed, must outlive the strip
 * \param selection which windows to list
 * \return the strip; free it with window_tab_strip_grouping_destroy()
 */
struct window_tab_strip *window_tab_strip_grouping_list_as_opened(
    const struct compositor_window_tree     *tree,
    const struct window_tab_strip_selection *selection
);

/** Frees strip. NULL is ignored. */
void window_tab_strip_grouping_destroy(struct window_tab_strip *strip);

/** Returns the workspaces: struct window_tab_workspace, in tree order, owned by the strip. */
GPtrArray *window_tab_strip_grouping_get_workspaces(struct window_tab_strip *strip);

#endif
