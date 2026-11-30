#ifndef DISPLAY_ARRANGEMENT_EDITOR_WINDOW_H
#define DISPLAY_ARRANGEMENT_EDITOR_WINDOW_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "compositor-output-list.h"

/* The editor's window: the monitors to drag, a hint, "Side by side" and "Lock arrangement". */

struct display_arrangement_editor_window;

struct display_arrangement_editor_window_handler {
    /* A monitor was dropped; arrangement is only valid during the call. */
    void (*handle_arrangement_changed)(void *user_data, const struct compositor_output_list *arrangement);
    void (*handle_side_by_side_requested)(void *user_data);
    /* is_locking is true for "Lock arrangement", false for "Unlock". */
    void (*handle_lock_requested)(void *user_data, bool is_locking);
};

struct display_arrangement_editor_window *display_arrangement_editor_window_create(
    GtkApplication                                         *gtk_application,
    int                                                     snap_distance,
    const struct display_arrangement_editor_window_handler *handler,
    void                                                   *user_data
);

/* Closes the window if it is still open. */
void display_arrangement_editor_window_destroy(struct display_arrangement_editor_window *window);

void display_arrangement_editor_window_show_outputs(
    struct display_arrangement_editor_window *window,
    const struct compositor_output_list      *outputs
);

void display_arrangement_editor_window_show_locked(struct display_arrangement_editor_window *window, bool is_locked);

/* Replaces the hint with message until the next change. */
void display_arrangement_editor_window_show_problem(struct display_arrangement_editor_window *window, const char *message);

#endif
