#ifndef DISPLAY_ARRANGEMENT_CANVAS_H
#define DISPLAY_ARRANGEMENT_CANVAS_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "outputs.h"

/** Monitors drawn as boxes at their places, which people drag to rearrange.
 *
 * The boxes are scaled to fit, as in the display settings of Windows. A
 * dragged monitor snaps beside the others and lines up with their edges and
 * centers.
 *
 * Style sheet names: the canvas is .display-canvas (with .locked while
 * locked), each monitor .display-screen (with .dragged while it is dragged),
 * its name .display-screen-name and its size and connector
 * .display-screen-details.
 */
struct display_arrangement_canvas;

struct display_arrangement_canvas_handler {
    /** A monitor was dropped at a new place.
     *
     * May not destroy the canvas.
     *
     * \param user_data   the user_data given to display_arrangement_canvas_create()
     * \param arrangement every monitor at its new place, the whole starting at
     *                    0,0; only valid during the call
     */
    void (*handle_arrangement_changed)(void *user_data, const struct compositor_output_list *arrangement);
};

/** Creates the canvas.
 *
 * \param snap_distance pixels on screen within which a dragged monitor lines up
 * \param handler       receives dropped arrangements; must outlive the canvas
 * \param user_data     passed to the handler
 * \return the canvas; free it with display_arrangement_canvas_destroy()
 */
struct display_arrangement_canvas *
display_arrangement_canvas_create(int snap_distance, const struct display_arrangement_canvas_handler *handler, void *user_data);

/** Frees the canvas. NULL is ignored.
 *
 * Destroy only after removing the root widget from its window.
 */
void display_arrangement_canvas_destroy(struct display_arrangement_canvas *canvas);

/** Returns the widget to put in a window; owned by the canvas. */
GtkWidget *display_arrangement_canvas_get_root_widget(struct display_arrangement_canvas *canvas);

/** Shows these monitors.
 *
 * During a drag the drag is cancelled, as the monitors changed under it.
 *
 * \param canvas  the canvas
 * \param outputs the monitors to draw at their places
 */
void display_arrangement_canvas_show_outputs(
    struct display_arrangement_canvas   *canvas,
    const struct compositor_output_list *outputs
);

/** Locks or unlocks the canvas.
 *
 * A locked canvas shows the monitors but does not let them be dragged.
 *
 * \param canvas    the canvas
 * \param is_locked true to stop dragging
 */
void display_arrangement_canvas_set_locked(struct display_arrangement_canvas *canvas, bool is_locked);

#endif
