#ifndef FOCUSED_APPLICATION_CHECK_H
#define FOCUSED_APPLICATION_CHECK_H

#include <stdbool.h>

#include "compositor-ipc-client.h"
#include "compositor-window-tree.h"

/*
 * Whether the person is using the application of a process, such as the one
 * that sent a notification: the window with keyboard focus is the window
 * process-window-lookup finds for the process, or another window of that
 * same application (the same process and name, so two X11 programs sharing
 * the X server's process ID do not count as one).
 */

/* process_id may be 0 and application_name NULL. proc_directory is "/proc" except in tests. */
bool focused_application_check_owns_focus(
    const struct compositor_window_tree *tree,
    int                                  process_id,
    const char                          *application_name,
    const char                          *proc_directory
);

/* tree is NULL when the connection broke; it is freed once the callback returns. */
typedef void (*focused_application_check_tree_callback)(const struct compositor_window_tree *tree, void *user_data);

/* Reads the window tree once. The client must outlive the request. */
void focused_application_check_read_tree(
    struct compositor_ipc_client           *client,
    focused_application_check_tree_callback callback,
    void                                   *user_data
);

#endif
