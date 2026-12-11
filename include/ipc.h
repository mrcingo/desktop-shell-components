#ifndef COMPOSITOR_IPC_CLIENT_H
#define COMPOSITOR_IPC_CLIENT_H

#include <stdint.h>

#include <gio/gio.h>
#include <json-glib/json-glib.h>

#include "ipc-message.h"

/** A client for the compositor's IPC socket.
 *
 * Sends requests with replies matched in order, and receives events once
 * subscribed.
 */

struct compositor_ipc_client;

struct compositor_ipc_client_handler {
    /** An event arrived. */
    void (*handle_event)(void *user_data, uint32_t event_type, JsonNode *event_payload);
    /** The connection is gone.
     *
     * Requests still waiting have received a NULL reply. May destroy the
     * client.
     */
    void (*handle_connection_lost)(void *user_data);
};

/** Receives the reply to a request.
 *
 * \param reply_payload the reply, or NULL if the connection broke before it came
 * \param user_data     the user_data given with the request
 */
typedef void (*compositor_ipc_reply_callback)(JsonNode *reply_payload, void *user_data);

/** Connects to the compositor.
 *
 * \param socket_path the IPC socket, usually the value of $SWAYSOCK
 * \param handler     the callbacks; not copied, must outlive the client
 * \param user_data   passed to every callback
 * \param error       set when connecting fails
 * \return the client, or NULL when connecting failed; free it with
 *         compositor_ipc_client_destroy()
 */
struct compositor_ipc_client *compositor_ipc_client_connect(
    const char                                 *socket_path,
    const struct compositor_ipc_client_handler *handler,
    void                                       *user_data,
    GError                                    **error
);
/** Takes over an already connected socket, as tests do.
 *
 * \param connection the connected compositor IPC socket
 * \param handler    the callbacks; not copied, must outlive the client
 * \param user_data  passed to every callback
 * \return the client; free it with compositor_ipc_client_destroy()
 */
struct compositor_ipc_client *compositor_ipc_client_create_for_connection(
    GSocketConnection                          *connection,
    const struct compositor_ipc_client_handler *handler,
    void                                       *user_data
);
/** Frees client. NULL is ignored. */
void compositor_ipc_client_destroy(struct compositor_ipc_client *client);

/** Sends a request.
 *
 * \param client         the client to send with
 * \param request_type   the kind of request
 * \param payload        the JSON payload, or NULL for none
 * \param reply_callback receives the reply; NULL to ignore it
 * \param user_data      passed to reply_callback
 */
void compositor_ipc_client_send_request(
    struct compositor_ipc_client    *client,
    enum compositor_ipc_request_type request_type,
    const char                      *payload,
    compositor_ipc_reply_callback    reply_callback,
    void                            *user_data
);

#endif
