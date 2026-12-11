#ifndef WINDOW_SNAP_OVERLAY_H
#define WINDOW_SNAP_OVERLAY_H

#include <gtk/gtk.h>

/** A see-through surface over one monitor while a title bar is pressed.
 *
 * It follows the pointer, reports the release, and draws where the window
 * will land with a short label. Positions are the monitor's pixels.
 */

struct window_snap_overlay_handler {
    /** The surface is on screen and can now be given the pointer press. */
    void (*handle_shown)(void *user_data);
    void (*handle_pointer_moved)(void *user_data, double x, double y);
    void (*handle_button_released)(void *user_data, double x, double y);
    /** The right button was pressed. */
    void (*handle_cancelled)(void *user_data);
};

struct window_snap_overlay;

/** Shows the overlay on a monitor.
 *
 * \param application the application that owns the overlay window
 * \param monitor     the monitor to cover, or NULL to let the compositor choose
 * \param handler     the callbacks; not copied, must outlive the overlay
 * \param user_data   passed to every handler call
 * \return the overlay; free with window_snap_overlay_destroy()
 */
struct window_snap_overlay *window_snap_overlay_create(
    GtkApplication                           *application,
    GdkMonitor                               *monitor, // NULL lets the compositor choose
    const struct window_snap_overlay_handler *handler,
    void                                     *user_data
);

/** Hides and frees overlay. NULL is ignored. */
void window_snap_overlay_destroy(struct window_snap_overlay *overlay);

/** Draws where the window will land.
 *
 * \param overlay the overlay
 * \param preview the area to draw, in the monitor's pixels, or NULL to draw nothing
 * \param label   the label, or NULL for none
 * \param opacity the preview's opacity in percent
 */
void window_snap_overlay_show_preview(
    struct window_snap_overlay *overlay,
    const GdkRectangle         *preview,
    const char                 *label,
    int                         opacity
);

#endif
