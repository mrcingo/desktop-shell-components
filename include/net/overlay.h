#ifndef NETWORK_CONNECTION_CHOOSER_OVERLAY_H
#define NETWORK_CONNECTION_CHOOSER_OVERLAY_H

#include <gtk/gtk.h>

/** Nearly invisible surfaces over every monitor, holding the chooser's panel.
 *
 * The panel opens on the monitor the pointer is on, next to the bar that
 * was clicked; a click anywhere else, the bar included, or Escape dismisses
 * it, like a flyout on Windows.
 */

struct network_connection_chooser_overlay_handler {
    /** Finds the space the bars reserve above and below the workspace.
     *
     * For the monitor with the connector; 0 when unknown.
     */
    void (*find_reserved_space)(void *user_data, const char *connector_name, int *above, int *below);
    /** Finds the connector of the focused monitor, or NULL.
     *
     * Used when the pointer's position does not arrive.
     */
    const char *(*find_focused_connector)(void *user_data);
    /** The panel is shown. */
    void (*handle_panel_shown)(void *user_data);
    /** The panel was dismissed.
     *
     * Called from an idle callback; may destroy the overlay.
     */
    void (*handle_dismissed)(void *user_data);
};

struct network_connection_chooser_overlay;

/** Shows the overlay with the panel.
 *
 * \param application the application that owns the surfaces
 * \param panel       the chooser's panel; the overlay holds a reference while it is shown
 * \param panel_width the panel's width in pixels
 * \param handler     the callbacks; not copied, must outlive the overlay
 * \param user_data   passed to every callback
 * \return the overlay; free it with network_connection_chooser_overlay_destroy()
 */
struct network_connection_chooser_overlay *network_connection_chooser_overlay_show(
    GtkApplication                                          *application,
    GtkWidget                                               *panel,
    int                                                      panel_width,
    const struct network_connection_chooser_overlay_handler *handler,
    void                                                    *user_data
);

/** Frees overlay. NULL is ignored. */
void network_connection_chooser_overlay_destroy(struct network_connection_chooser_overlay *overlay);

#endif
