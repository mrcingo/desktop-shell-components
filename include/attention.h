#ifndef COMPOSITOR_ATTENTION_REQUESTS_H
#define COMPOSITOR_ATTENTION_REQUESTS_H

#include <gio/gio.h>

/** Counts the windows that ask for attention and focuses the latest of them.
 *
 * A window asks for attention when the compositor marks it urgent; this is
 * followed through the compositor's IPC socket. The window tree is read
 * again only when a window's urgency changes or a window closes.
 */
struct compositor_attention_requests;

struct compositor_attention_requests_handler {
    /** The number of urgent windows changed.
     *
     * Only called when the count differs from the last one.
     *
     * \param user_data           the user_data given when creating
     * \param urgent_window_count the new number of windows asking for attention
     */
    void (*handle_count_changed)(void *user_data, int urgent_window_count);
};

/** Connects to the compositor and starts following urgent windows.
 *
 * \param socket_path the compositor's IPC socket
 * \param handler     receives count changes; must outlive the requests
 * \param user_data   passed to the handler
 * \param error       set when the socket cannot be reached
 * \return the requests, or NULL on error; free them with compositor_attention_requests_destroy()
 */
struct compositor_attention_requests *compositor_attention_requests_connect(
    const char                                         *socket_path,
    const struct compositor_attention_requests_handler *handler,
    void                                               *user_data,
    GError                                            **error
);

/** Takes over an already connected socket, as tests do.
 *
 * \param connection a connection to the compositor's IPC socket
 * \param handler    receives count changes; must outlive the requests
 * \param user_data  passed to the handler
 * \return the requests; free them with compositor_attention_requests_destroy()
 */
struct compositor_attention_requests *compositor_attention_requests_create_for_connection(
    GSocketConnection                                  *connection,
    const struct compositor_attention_requests_handler *handler,
    void                                               *user_data
);

/** Disconnects and frees the requests. NULL is ignored. */
void compositor_attention_requests_destroy(struct compositor_attention_requests *requests);

/** Returns how many windows currently ask for attention. */
int compositor_attention_requests_get_count(const struct compositor_attention_requests *requests);

/** Focuses the window that most recently asked for attention. */
void compositor_attention_requests_focus_latest(struct compositor_attention_requests *requests);

#endif
