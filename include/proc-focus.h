#ifndef PROCESS_WINDOW_FOCUSING_H
#define PROCESS_WINDOW_FOCUSING_H

#include <stdbool.h>

#include "ipc.h"

/** Brings up the window of a process.
 *
 * Reads the compositor's window tree, picks the window (see proc-window.h)
 * and focuses it by its container ID, which also switches to its workspace
 * and tab.
 */

/** Receives the result of a focusing request.
 *
 * \param focused   whether a window was found and asked to take focus
 * \param user_data the user_data given with the request
 */
typedef void (*process_window_focusing_callback)(bool focused, void *user_data);

/** Focuses the window of a process.
 *
 * \param client           the compositor connection; must outlive the request
 * \param process_id       the process whose window is wanted
 * \param application_name the application name to match when the process has no window, or NULL
 * \param callback         called with the result, or NULL
 * \param user_data        passed to callback
 */
void process_window_focusing_focus(
    struct compositor_ipc_client    *client,
    int                              process_id,
    const char                      *application_name,
    process_window_focusing_callback callback,
    void                            *user_data
);

#endif
