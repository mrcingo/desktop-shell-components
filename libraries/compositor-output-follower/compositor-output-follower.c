#include <glib.h>

#include "compositor-ipc-client.h"
#include "compositor-output-follower.h"
#include "typed-json-member-lookup.h"

static const char subscribed_event_names[] = "[\"output\", \"workspace\"]";

struct compositor_output_follower {
    struct compositor_ipc_client                    *ipc_client;
    const struct compositor_output_follower_handler *handler;
    void                                            *user_data;

    struct compositor_output_list *outputs;
    bool                           is_request_pending; // at most one GET_OUTPUTS at a time
    bool                           is_refresh_wanted;  // something changed while one was pending
};

static void request_outputs(struct compositor_output_follower *follower);

/* Takes ownership of outputs. */
static void
report_outputs_if_changed(
    struct compositor_output_follower *follower,
    struct compositor_output_list     *outputs
)
{
    if (compositor_output_list_equal(follower->outputs, outputs)) {
        compositor_output_list_destroy(outputs);
        return;
    }

    compositor_output_list_destroy(follower->outputs);

    follower->outputs = outputs;

    follower->handler->handle_outputs_changed(follower->user_data, outputs);
}

/* A NULL reply means the connection is gone; handle_connection_lost reports that. */
static void
handle_outputs_reply(
    JsonNode *reply_payload,
    void     *user_data
)
{
    struct compositor_output_follower *follower = user_data;

    follower->is_request_pending = false;

    if (reply_payload == NULL) {
        return;
    }

    if (follower->is_refresh_wanted) {
        request_outputs(follower);
    }

    report_outputs_if_changed(follower, compositor_output_list_from_reply(reply_payload));
}

static void
request_outputs(
    struct compositor_output_follower *follower
)
{
    if (follower->is_request_pending) {
        follower->is_refresh_wanted = true;
        return;
    }

    follower->is_request_pending = true;
    follower->is_refresh_wanted  = false;

    compositor_ipc_client_send_request(
        follower->ipc_client,
        COMPOSITOR_IPC_REQUEST_GET_OUTPUTS,
        NULL,
        handle_outputs_reply,
        follower
    );
}

/* sway reports a configuration reload as a workspace event with change "reload"; other workspace changes do not move monitors.
 */
static bool
is_configuration_reload(
    JsonNode *event_payload
)
{
    const char *change = typed_json_lookup_string_member(typed_json_root_object(event_payload), "change");

    return g_strcmp0(change, "reload") == 0;
}

static void
report_configuration_reload(
    struct compositor_output_follower *follower
)
{
    if (follower->handler->handle_configuration_reloaded != NULL) {
        follower->handler->handle_configuration_reloaded(follower->user_data);
    }
}

static void
handle_workspace_event(
    struct compositor_output_follower *follower,
    JsonNode                          *event_payload
)
{
    if (!is_configuration_reload(event_payload)) {
        return;
    }

    report_configuration_reload(follower);
    request_outputs(follower);
}

static void
handle_event(
    void     *user_data,
    uint32_t  event_type,
    JsonNode *event_payload
)
{
    if (event_type == COMPOSITOR_IPC_EVENT_OUTPUT_CHANGED) {
        request_outputs(user_data);
        return;
    }

    if (event_type == COMPOSITOR_IPC_EVENT_WORKSPACE_CHANGED) {
        handle_workspace_event(user_data, event_payload);
    }
}

static void
handle_connection_lost(
    void *user_data
)
{
    struct compositor_output_follower *follower = user_data;

    follower->handler->handle_connection_lost(follower->user_data);
}

static const struct compositor_ipc_client_handler ipc_client_handler = {
    .handle_event           = handle_event,
    .handle_connection_lost = handle_connection_lost,
};

static void
start_following(
    struct compositor_output_follower *follower
)
{
    compositor_ipc_client_send_request(
        follower->ipc_client,
        COMPOSITOR_IPC_REQUEST_SUBSCRIBE_TO_EVENTS,
        subscribed_event_names,
        NULL,
        NULL
    );
    request_outputs(follower);
}

static struct compositor_output_follower *
create_follower(
    const struct compositor_output_follower_handler *handler,
    void                                            *user_data
)
{
    struct compositor_output_follower *follower = g_new0(struct compositor_output_follower, 1);

    follower->handler   = handler;
    follower->user_data = user_data;

    return follower;
}

struct compositor_output_follower *
compositor_output_follower_connect(
    const char                                      *socket_path,
    const struct compositor_output_follower_handler *handler,
    void                                            *user_data,
    GError                                         **error
)
{
    struct compositor_output_follower *follower = create_follower(handler, user_data);

    follower->ipc_client = compositor_ipc_client_connect(socket_path, &ipc_client_handler, follower, error);

    if (follower->ipc_client == NULL) {
        compositor_output_follower_destroy(follower);
        return NULL;
    }

    start_following(follower);

    return follower;
}

struct compositor_output_follower *
compositor_output_follower_create_for_connection(
    GSocketConnection                               *connection,
    const struct compositor_output_follower_handler *handler,
    void                                            *user_data
)
{
    struct compositor_output_follower *follower = create_follower(handler, user_data);

    follower->ipc_client = compositor_ipc_client_create_for_connection(connection, &ipc_client_handler, follower);

    start_following(follower);

    return follower;
}

void
compositor_output_follower_destroy(
    struct compositor_output_follower *follower
)
{
    if (follower == NULL) {
        return;
    }

    g_clear_pointer(&follower->ipc_client, compositor_ipc_client_destroy);
    compositor_output_list_destroy(follower->outputs);
    g_free(follower);
}

const struct compositor_output_list *
compositor_output_follower_get_outputs(
    const struct compositor_output_follower *follower
)
{
    return follower->outputs;
}

static void
log_failed_command(
    JsonNode *result
)
{
    JsonObject *result_object = typed_json_root_object(result);
    const char *error_text    = typed_json_lookup_string_member(result_object, "error");

    if (error_text == NULL) {
        error_text = "no reason given";
    }

    if (typed_json_lookup_boolean_member(result_object, "success", false)) {
        return;
    }

    g_message("The compositor refused a monitor command: %s", error_text);
}

/* The reply holds one result per command. */
static void
handle_command_reply(
    JsonNode *reply_payload,
    void     *user_data
)
{
    JsonArray *results      = typed_json_root_array(reply_payload);
    guint      result_count = typed_json_count_array_elements(results);

    for (guint i = 0; i < result_count; i++) {
        log_failed_command(json_array_get_element(results, i));
    }
}

void
compositor_output_follower_run_commands(
    struct compositor_output_follower *follower,
    const char                        *commands
)
{
    compositor_ipc_client_send_request(
        follower->ipc_client,
        COMPOSITOR_IPC_REQUEST_RUN_COMMAND,
        commands,
        handle_command_reply,
        NULL
    );
}
