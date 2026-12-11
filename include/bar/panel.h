#ifndef WORKSPACE_WINDOW_BAR_PANEL_H
#define WORKSPACE_WINDOW_BAR_PANEL_H

#include <stdint.h>

#include <gtk/gtk.h>

#include "tree.h"
#include "bar/config.h"

/** The bar along one edge of one monitor.
 *
 * Lists the windows of the workspace shown there, or of every workspace, as
 * buttons or as tabs. The focused window is highlighted.
 */
struct workspace_window_bar_panel_handler {
    /** A window's entry was clicked.
     *
     * \param user_data     the user_data given to workspace_window_bar_panel_create()
     * \param container_id  the compositor's id of the clicked window
     * \param mouse_button  0 for left, 1 for middle and 2 for right
     * \param menu_parent   a widget that lives as long as the panel, for a menu
     * \param menu_position the entry's place in menu_parent
     */
    void (*handle_window_clicked)(
        void               *user_data,
        int64_t             container_id,
        int                 mouse_button,
        GtkWidget          *menu_parent,
        const GdkRectangle *menu_position
    );

    /** The close button of a tab was clicked.
     *
     * \param user_data    the user_data given to workspace_window_bar_panel_create()
     * \param container_id the compositor's id of the tab's window
     */
    void (*handle_window_close_clicked)(void *user_data, int64_t container_id);
};

struct workspace_window_bar_panel;

/** Creates the panel.
 *
 * \param application the application that owns the panel's window
 * \param monitor     the monitor the panel lies on
 * \param settings    the bar settings; not owned, must outlive the panel
 * \param handler     receives clicks; must outlive the panel
 * \param user_data   passed to the handler
 * \return the panel; free it with workspace_window_bar_panel_destroy()
 */
struct workspace_window_bar_panel *workspace_window_bar_panel_create(
    GtkApplication                                  *application,
    GdkMonitor                                      *monitor,
    const struct workspace_window_bar_settings      *settings,
    const struct workspace_window_bar_panel_handler *handler,
    void                                            *user_data
);

/** Frees the panel. NULL is ignored. */
void workspace_window_bar_panel_destroy(struct workspace_window_bar_panel *panel);

/** Returns the connector name of the panel's monitor, such as eDP-1. */
const char *workspace_window_bar_panel_get_output_name(struct workspace_window_bar_panel *panel);

/** Sets the height of sway's bar.
 *
 * Applies at the next workspace_window_bar_panel_show_windows().
 *
 * \param panel           the panel
 * \param sway_bar_height the height set in sway's bar configuration, 0 when none
 */
void workspace_window_bar_panel_set_sway_bar_height(struct workspace_window_bar_panel *panel, int sway_bar_height);

/** Shows the windows of tree.
 *
 * Shows nothing while the compositor does not know the panel's monitor.
 *
 * \param panel the panel
 * \param tree  the compositor's current window tree
 */
void
workspace_window_bar_panel_show_windows(struct workspace_window_bar_panel *panel, const struct compositor_window_tree *tree);

#endif
