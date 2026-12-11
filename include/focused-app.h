#ifndef FOCUSED_APPLICATION_CHECK_H
#define FOCUSED_APPLICATION_CHECK_H

#include <stdbool.h>

#include "ipc.h"
#include "tree.h"

/** Whether the person is using the application of a process.
 *
 * Such a process is, for example, the one that sent a notification. The
 * window with keyboard focus must be the window process-window-lookup finds
 * for the process, or another window of that same application (the same
 * process and name, so two X11 programs sharing the X server's process ID do
 * not count as one).
 */

/** Tells whether the focused window belongs to the application of a process.
 *
 * \param tree             the compositor's window tree
 * \param process_id       the process, or 0
 * \param application_name the application's name, or NULL
 * \param proc_directory   "/proc" except in tests
 * \return true when the focused window belongs to the application
 */
bool focused_application_check_owns_focus(
    const struct compositor_window_tree *tree,
    int                                  process_id,
    const char                          *application_name,
    const char                          *proc_directory
);

/** Receives the window tree.
 *
 * \param tree      the window tree, freed once the callback returns; NULL when
 *                  the connection broke
 * \param user_data the user_data given to focused_application_check_read_tree()
 */
typedef void (*focused_application_check_tree_callback)(const struct compositor_window_tree *tree, void *user_data);

/** Reads the window tree once.
 *
 * \param client    the compositor connection; must outlive the request
 * \param callback  receives the tree
 * \param user_data passed to callback
 */
void focused_application_check_read_tree(
    struct compositor_ipc_client           *client,
    focused_application_check_tree_callback callback,
    void                                   *user_data
);

#endif
