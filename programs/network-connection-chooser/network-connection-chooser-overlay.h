#ifndef NETWORK_CONNECTION_CHOOSER_OVERLAY_H
#define NETWORK_CONNECTION_CHOOSER_OVERLAY_H

#include <gtk/gtk.h>

/*
 * Nearly invisible surfaces over every monitor, holding the chooser's
 * panel. The panel opens on the monitor the pointer is on, next to the bar
 * that was clicked; a click anywhere else, the bar included, or Escape
 * dismisses it, like a flyout on Windows.
 */

struct network_connection_chooser_overlay_handler {
    /* Space the bars reserve above and below the workspace on the monitor with the connector; 0 when unknown. */
    void (*find_reserved_space)(void *user_data, const char *connector_name, int *above, int *below);
    /* The connector of the focused monitor, or NULL; used when the pointer's position does not arrive. */
    const char *(*find_focused_connector)(void *user_data);
    void (*handle_panel_shown)(void *user_data);
    /* Called from an idle callback; may destroy the overlay. */
    void (*handle_dismissed)(void *user_data);
};

struct network_connection_chooser_overlay;

/* The overlay holds a reference to panel while it is shown. */
struct network_connection_chooser_overlay *network_connection_chooser_overlay_show(
    GtkApplication                                          *application,
    GtkWidget                                               *panel,
    int                                                      panel_width,
    const struct network_connection_chooser_overlay_handler *handler,
    void                                                    *user_data
);

void network_connection_chooser_overlay_destroy(struct network_connection_chooser_overlay *overlay);

#endif
