#ifndef DISPLAY_ARRANGEMENT_CANVAS_H
#define DISPLAY_ARRANGEMENT_CANVAS_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "compositor-output-list.h"

/*
 * Monitors drawn as boxes at their places, scaled to fit, that people drag
 * to rearrange, as in the display settings of Windows. A dragged monitor
 * snaps beside the others and lines up with their edges and centers.
 *
 * Style sheet names: the canvas is .display-arrangement-canvas (with
 * .locked while locked), each monitor .display-arrangement-screen (with
 * .dragged while it is dragged), its name .display-arrangement-screen-name
 * and its size and connector .display-arrangement-screen-details.
 */

struct display_arrangement_canvas;

struct display_arrangement_canvas_handler {
    /*
     * A monitor was dropped at a new place. arrangement holds every monitor
     * at its new place, the whole starting at 0,0; it is only valid during
     * the call. May not destroy the canvas.
     */
    void (*handle_arrangement_changed)(void *user_data, const struct compositor_output_list *arrangement);
};

/* snap_distance is in pixels on screen. */
struct display_arrangement_canvas *
display_arrangement_canvas_create(int snap_distance, const struct display_arrangement_canvas_handler *handler, void *user_data);

/* Destroy only after removing the root widget from its window. */
void display_arrangement_canvas_destroy(struct display_arrangement_canvas *canvas);

GtkWidget *display_arrangement_canvas_get_root_widget(struct display_arrangement_canvas *canvas);

/* Shows these monitors. During a drag the drag is cancelled, as the monitors changed under it. */
void display_arrangement_canvas_show_outputs(
    struct display_arrangement_canvas   *canvas,
    const struct compositor_output_list *outputs
);

/* A locked canvas shows the monitors but does not let them be dragged. */
void display_arrangement_canvas_set_locked(struct display_arrangement_canvas *canvas, bool is_locked);

#endif
