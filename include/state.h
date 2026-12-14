#ifndef COMPOSITOR_STATE_TRACKER_H
#define COMPOSITOR_STATE_TRACKER_H

#include <stdbool.h>
#include <stdint.h>

#include <gio/gio.h>

#include "ipc.h"
#include "tree.h"
#include "focus-history.h"

/** Keeps an up-to-date picture of the compositor.
 *
 * Holds the window tree, refreshed whenever windows, workspaces or outputs
 * change, and the window focus history. Also reports key binding commands,
 * so a binding such as "bindsym Mod1+Tab nop my-command" can drive a
 * component without spawning a process per key press.
 */

struct compositor_state_tracker;

struct compositor_state_tracker_handler {
    /** The window tree changed.
     *
     * tree stays valid until the next update or until destroy.
     */
    void (*handle_window_tree_updated)(void *user_data, const struct compositor_window_tree *tree);
    /** A key binding just ran command, such as "nop ...". */
    void (*handle_key_binding_command)(void *user_data, const char *command);
    /** The compositor is exiting or the connection broke.
     *
     * The handler may destroy the tracker.
     */
    void (*handle_compositor_gone)(void *user_data);
    /** The compositor reloaded its configuration ("swaymsg reload").
     *
     * Optional; may be NULL.
     */
    void (*handle_compositor_configuration_reloaded)(void *user_data);
};

/** Connects to the compositor and starts tracking it.
 *
 * \param socket_path the compositor's IPC socket
 * \param handler     the callbacks; not copied, must outlive the tracker
 * \param user_data   passed to every callback
 * \param error       set when connecting fails
 * \return the tracker, or NULL when connecting failed; free it with
 *         compositor_state_tracker_destroy()
 */
struct compositor_state_tracker *compositor_state_tracker_connect(
    const char                                    *socket_path,
    const struct compositor_state_tracker_handler *handler,
    void                                          *user_data,
    GError                                       **error
);
/** Starts tracking over an already connected socket.
 *
 * \param connection the connected compositor IPC socket, taken over
 * \param handler    the callbacks; not copied, must outlive the tracker
 * \param user_data  passed to every callback
 * \return the tracker; free it with compositor_state_tracker_destroy()
 */
struct compositor_state_tracker *compositor_state_tracker_create_for_connection(
    GSocketConnection                             *connection,
    const struct compositor_state_tracker_handler *handler,
    void                                          *user_data
);
/** Frees tracker. NULL is ignored. */
void compositor_state_tracker_destroy(struct compositor_state_tracker *tracker);

/** Returns the latest window tree, or NULL until the first tree has arrived. */
const struct compositor_window_tree *compositor_state_tracker_get_window_tree(struct compositor_state_tracker *tracker);
/** Returns the window focus history. */
const struct window_focus_history   *compositor_state_tracker_get_focus_history(struct compositor_state_tracker *tracker);

/** Asks the compositor to focus the window with container_id. */
void compositor_state_tracker_focus_window(struct compositor_state_tracker *tracker, int64_t container_id);

/** Asks the compositor to close the window, as its close button would. */
void compositor_state_tracker_close_window(struct compositor_state_tracker *tracker, int64_t container_id);

/** Turns following title changes on or off.
 *
 * Title changes are ignored by default, as most components never show a
 * title. Turn them on for a component whose labels include the title.
 */
void compositor_state_tracker_follow_title_changes(struct compositor_state_tracker *tracker, bool follows_title_changes);

/** Turns following fullscreen changes on or off.
 *
 * Fullscreen changes are ignored by default too. Turn them on for a
 * component that shows fullscreen windows apart.
 */
void
compositor_state_tracker_follow_fullscreen_changes(struct compositor_state_tracker *tracker, bool follows_fullscreen_changes);

/** Reads the window tree again.
 *
 * sway reports no event when windows are resized or a layout changes, so a
 * component that shows sizes calls this after key bindings, which do the
 * resizing.
 */
void compositor_state_tracker_refresh_window_tree(struct compositor_state_tracker *tracker);

/** Tells every component that windows were moved or resized.
 *
 * Commands sent over IPC, unlike key bindings, leave no trace other
 * components see. This sends a tick after them, upon which every state
 * tracker reads the window tree again. Call it after such commands.
 */
void compositor_state_tracker_announce_layout_change(struct compositor_state_tracker *tracker);

/** Returns the IPC client, for further requests such as reading the bar's appearance. */
struct compositor_ipc_client *compositor_state_tracker_get_ipc_client(struct compositor_state_tracker *tracker);

#endif
