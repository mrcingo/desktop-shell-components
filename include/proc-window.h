#ifndef PROCESS_WINDOW_LOOKUP_H
#define PROCESS_WINDOW_LOOKUP_H

#include "tree.h"

/** The window that belongs to a process, such as the one that sent a notification.
 *
 * The process's own window, else the window of its nearest parent (a
 * terminal running a script), else of a child it started, else a window
 * whose application name matches, ignoring case. Names are compared here,
 * never put into compositor commands.
 */

/** Finds the window that belongs to a process.
 *
 * \param tree             the compositor's window tree
 * \param process_id       the process, or 0
 * \param application_name the application name to match, or NULL
 * \param proc_directory   "/proc" except in tests
 * \return the window, or NULL when nothing matches
 */
const struct compositor_window *process_window_lookup_find(
    const struct compositor_window_tree *tree,
    int                                  process_id,
    const char                          *application_name,
    const char                          *proc_directory
);

/** Reads a process's parent from /proc.
 *
 * \param proc_directory "/proc" except in tests
 * \param process_id     the process
 * \return the parent's process ID, or 0 when unknown
 */
int process_window_lookup_read_parent_process_id(const char *proc_directory, int process_id);

#endif
