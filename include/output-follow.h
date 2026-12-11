#ifndef COMPOSITOR_OUTPUT_FOLLOWER_H
#define COMPOSITOR_OUTPUT_FOLLOWER_H

#include <gio/gio.h>

#include "outputs.h"

/** Keeps the list of switched-on monitors current.
 *
 * It follows the compositor's IPC socket: monitors plugged in or out,
 * moved, resized, and the configuration reloaded.
 */

struct compositor_output_follower;

struct compositor_output_follower_handler {
    /** Reports the new list; only called when it differs from the last one.
     *
     * outputs stays valid until the next call.
     */
    void (*handle_outputs_changed)(void *user_data, const struct compositor_output_list *outputs);
    /** The compositor read its configuration again. May be NULL. */
    void (*handle_configuration_reloaded)(void *user_data);
    /** The compositor went away. May destroy the follower. */
    void (*handle_connection_lost)(void *user_data);
};

/** Connects to the compositor and starts following its monitors.
 *
 * \param socket_path the compositor's IPC socket
 * \param handler     the callbacks; not copied, must outlive the follower
 * \param user_data   passed to every handler call
 * \param error       set when the connection fails
 * \return the follower, or NULL when the connection fails;
 *         free with compositor_output_follower_destroy()
 */
struct compositor_output_follower *compositor_output_follower_connect(
    const char                                      *socket_path,
    const struct compositor_output_follower_handler *handler,
    void                                            *user_data,
    GError                                         **error
);

/** Takes over an already connected socket, as tests do.
 *
 * \param connection the connected socket
 * \param handler    the callbacks; not copied, must outlive the follower
 * \param user_data  passed to every handler call
 * \return the follower; free with compositor_output_follower_destroy()
 */
struct compositor_output_follower *compositor_output_follower_create_for_connection(
    GSocketConnection                               *connection,
    const struct compositor_output_follower_handler *handler,
    void                                            *user_data
);

/** Disconnects and frees follower. NULL is ignored. */
void compositor_output_follower_destroy(struct compositor_output_follower *follower);

/** Gets the current monitors.
 *
 * \param follower the follower
 * \return the monitors, or NULL until the compositor has answered
 */
const struct compositor_output_list *compositor_output_follower_get_outputs(const struct compositor_output_follower *follower);

/** Runs compositor commands, such as the ones that move monitors.
 *
 * Failures are logged.
 *
 * \param follower the follower
 * \param commands the commands to run
 */
void compositor_output_follower_run_commands(struct compositor_output_follower *follower, const char *commands);

#endif
