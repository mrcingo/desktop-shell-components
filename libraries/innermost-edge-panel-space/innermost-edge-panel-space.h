#ifndef INNERMOST_EDGE_PANEL_SPACE_H
#define INNERMOST_EDGE_PANEL_SPACE_H

#include "layer-shell-window.h"

/*
 * Keeps a panel next to the windows, inside every other panel on the same
 * edge, such as sway's bar, whichever of them started first.
 *
 * sway gives edge space to panels layer by layer (overlay, top, bottom,
 * background) and, within a layer, oldest first. Panels that start again
 * together, on a configuration reload or when a monitor connects, would get
 * the edge in random order. So a one pixel spacer on the background layer,
 * which comes last, reserves the panel's space, and the panel, reserving
 * none itself, moves into that space with a negative margin. The spacer
 * follows the panel's size and sits under it.
 */

struct innermost_edge_panel_space;

/*
 * panel_window must be a layer-shell window anchored to edge that reserves
 * no space, and not yet shown. It is not owned and must outlive the space.
 */
struct innermost_edge_panel_space *innermost_edge_panel_space_create(
    GtkApplication               *application,
    GtkWindow                    *panel_window,
    GdkMonitor                   *monitor,
    enum layer_shell_window_edges edge
);

void innermost_edge_panel_space_destroy(struct innermost_edge_panel_space *space);

#endif
