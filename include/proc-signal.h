#ifndef PROCESS_SIGNAL_HANDLE_H
#define PROCESS_SIGNAL_HANDLE_H

#include <stdbool.h>

#include <glib.h>

/** A handle on one process (a pidfd), taken when a menu opens.
 *
 * A signal sent later reaches that process and never a new one that reused
 * its ID. Refuses process IDs 0 and 1 and the calling process itself.
 */

struct process_signal_handle;

/** Opens a handle on a process.
 *
 * \param process_id the process
 * \param error      set when the process is gone or refused
 * \return the handle, or NULL with error set; free with process_signal_handle_close()
 */
struct process_signal_handle *process_signal_handle_open(int process_id, GError **error);

/** Closes and frees handle. NULL is ignored. */
void process_signal_handle_close(struct process_signal_handle *handle);

/** Sends signal_number to the process; returns false with error set when that fails. */
bool process_signal_handle_send(const struct process_signal_handle *handle, int signal_number, GError **error);

#endif
