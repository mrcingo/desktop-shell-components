#ifndef WORKSPACE_WINDOW_BAR_TAB_STRIP_H
#define WORKSPACE_WINDOW_BAR_TAB_STRIP_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "tab-groups.h"

/** The windows of a bar laid out in one row.
 *
 * Per workspace (named when every workspace is listed), windows that share a
 * screen sit side by side, with a gap before other windows, as browsers show
 * tab groups. Every window is a direct child of the row, so tabs can share
 * its width equally.
 */
struct workspace_window_bar_tab_strip_layout {
    /** Creates the widget for one window: a button or a tab.
     *
     * \param user_data the user_data of this layout
     * \param window    the window to show
     * \return the new widget
     */
    GtkWidget *(*create_window_entry)(void *user_data, const struct compositor_window *window);
    void *user_data;

    bool shows_workspace_names;
    bool separates_groups; // a gap between groups; false lists windows without one
};

/** Appends the strip's windows to a row.
 *
 * \param entry_row a horizontal GtkBox
 * \param strip     the windows grouped into tabs
 * \param layout    how entries are made and grouped
 */
void workspace_window_bar_tab_strip_fill(
    GtkWidget                                          *entry_row,
    struct window_tab_strip                            *strip,
    const struct workspace_window_bar_tab_strip_layout *layout
);

#endif
