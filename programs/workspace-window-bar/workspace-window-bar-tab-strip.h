#ifndef WORKSPACE_WINDOW_BAR_TAB_STRIP_H
#define WORKSPACE_WINDOW_BAR_TAB_STRIP_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "window-tab-strip-grouping.h"

/*
 * The windows of a bar laid out in one row: per workspace (named when every
 * workspace is listed), windows that share a screen side by side, and a gap
 * before other windows, as browsers show tab groups. Every window is a
 * direct child of the row, so tabs can share its width equally.
 */

struct workspace_window_bar_tab_strip_layout {
    /* The widget for one window: a button or a tab. */
    GtkWidget *(*create_window_entry)(void *user_data, const struct compositor_window *window);
    void *user_data;

    bool shows_workspace_names;
    bool separates_groups; // a gap between groups; false lists windows without one
};

/* Appends the strip's windows to entry_row, a horizontal GtkBox. */
void workspace_window_bar_tab_strip_fill(
    GtkWidget                                          *entry_row,
    struct window_tab_strip                            *strip,
    const struct workspace_window_bar_tab_strip_layout *layout
);

#endif
