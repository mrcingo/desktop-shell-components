#ifndef COMPOSITOR_OUTPUT_FOLLOWER_H
#define COMPOSITOR_OUTPUT_FOLLOWER_H

#include <gio/gio.h>

#include "compositor-output-list.h"

/*
 * Keeps the list of switched-on monitors current through the compositor's
 * IPC socket: monitors plugged in or out, moved, resized, and the
 * configuration reloaded.
 */

struct compositor_output_follower;

struct compositor_output_follower_handler {
    /* Only called when the list differs from the last one. outputs stays valid until the next call. */
    void (*handle_outputs_changed)(void *user_data, const struct compositor_output_list *outputs);
    /* The compositor read its configuration again. May be NULL. */
    void (*handle_configuration_reloaded)(void *user_data);
    /* The compositor went away. May destroy the follower. */
    void (*handle_connection_lost)(void *user_data);
};

struct compositor_output_follower *compositor_output_follower_connect(
    const char                                      *socket_path,
    const struct compositor_output_follower_handler *handler,
    void                                            *user_data,
    GError                                         **error
);

/* Takes over an already connected socket, as tests do. */
struct compositor_output_follower *compositor_output_follower_create_for_connection(
    GSocketConnection                               *connection,
    const struct compositor_output_follower_handler *handler,
    void                                            *user_data
);

void compositor_output_follower_destroy(struct compositor_output_follower *follower);

/* NULL until the compositor has answered. */
const struct compositor_output_list *compositor_output_follower_get_outputs(const struct compositor_output_follower *follower);

/* Runs compositor commands, such as the ones that move monitors; failures are logged. */
void compositor_output_follower_run_commands(struct compositor_output_follower *follower, const char *commands);

#endif
