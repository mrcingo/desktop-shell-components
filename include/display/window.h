#ifndef DISPLAY_ARRANGEMENT_EDITOR_WINDOW_H
#define DISPLAY_ARRANGEMENT_EDITOR_WINDOW_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "outputs.h"

/** The editor's window: the monitors to drag, a hint, "Side by side" and "Lock arrangement". */
struct display_arrangement_editor_window;

struct display_arrangement_editor_window_handler {
    /** A monitor was dropped.
     *
     * \param user_data   the user_data given to display_arrangement_editor_window_create()
     * \param arrangement every monitor at its new place; only valid during the call
     */
    void (*handle_arrangement_changed)(void *user_data, const struct compositor_output_list *arrangement);
    void (*handle_side_by_side_requested)(void *user_data);
    /** "Lock arrangement" or "Unlock" was clicked.
     *
     * \param user_data  the user_data given to display_arrangement_editor_window_create()
     * \param is_locking true for "Lock arrangement", false for "Unlock"
     */
    void (*handle_lock_requested)(void *user_data, bool is_locking);
};

/** Creates and shows the editor's window.
 *
 * \param gtk_application the application that owns the window
 * \param snap_distance   pixels on screen within which a dragged monitor lines up
 * \param handler         receives the user's requests; must outlive the window
 * \param user_data       passed to the handler
 * \return the window; free it with display_arrangement_editor_window_destroy()
 */
struct display_arrangement_editor_window *display_arrangement_editor_window_create(
    GtkApplication                                         *gtk_application,
    int                                                     snap_distance,
    const struct display_arrangement_editor_window_handler *handler,
    void                                                   *user_data
);

/** Closes the window if it is still open, and frees it. NULL is ignored. */
void display_arrangement_editor_window_destroy(struct display_arrangement_editor_window *window);

/** Shows these monitors at their places.
 *
 * \param window  the window
 * \param outputs the monitors to draw
 */
void display_arrangement_editor_window_show_outputs(
    struct display_arrangement_editor_window *window,
    const struct compositor_output_list      *outputs
);

/** Shows whether the arrangement is locked; a locked one cannot be dragged.
 *
 * \param window    the window
 * \param is_locked true when the arrangement is locked
 */
void display_arrangement_editor_window_show_locked(struct display_arrangement_editor_window *window, bool is_locked);

/** Replaces the hint with message until the next change.
 *
 * \param window  the window
 * \param message the problem to show
 */
void display_arrangement_editor_window_show_problem(struct display_arrangement_editor_window *window, const char *message);

#endif
