#ifndef WINDOW_CONTEXT_MENU_TARGET_H
#define WINDOW_CONTEXT_MENU_TARGET_H

#include <stdbool.h>
#include <stdint.h>

#include "tree.h"
#include "proc-info.h"
#include "proc-signal.h"

/** Everything a window menu shows and acts on, taken when the menu opens.
 *
 * The window's details, its process and a handle for signalling exactly
 * that process.
 */

struct window_context_menu_target {
    int64_t container_id;
    char   *title;
    char   *application_name;
    bool    is_floating;
    bool    is_fullscreen;
    bool    is_sticky;
    bool    is_x11_window;
    char   *capture_identifier; // for screenshots; NULL when the compositor offers none

    /* NULL for X11 windows, whose process ID is the X server's, or when the process is gone. */
    struct process_information_snapshot *process;
    struct process_signal_handle        *signal_handle;
};

/** Takes the details of a window and its process.
 *
 * \param window         the window
 * \param proc_directory "/proc" except in tests
 * \return the target; free it with window_context_menu_target_destroy()
 */
struct window_context_menu_target *
window_context_menu_target_create(const struct compositor_window *window, const char *proc_directory);

/** Frees target. NULL is ignored. */
void window_context_menu_target_destroy(struct window_context_menu_target *target);

/** Describes the target's process.
 *
 * \param target the target
 * \return "foot  PID 4123  312 MiB", or "foot  X11 window"; free it with g_free()
 */
char *window_context_menu_target_describe_process(const struct window_context_menu_target *target);

#endif
