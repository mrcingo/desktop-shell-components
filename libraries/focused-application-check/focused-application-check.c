#include "focused-application-check.h"
#include "process-window-lookup.h"

static const struct compositor_window *
find_focused_window(
    const struct compositor_window_tree *tree
)
{
    for (guint i = 0; i < tree->all_windows->len; i++) {
        const struct compositor_window *window = g_ptr_array_index(tree->all_windows, i);

        if (window->has_keyboard_focus) {
            return window;
        }
    }

    return NULL;
}

static bool
belong_to_one_application(
    const struct compositor_window *first,
    const struct compositor_window *second
)
{
    if (first->container_id == second->container_id) {
        return true;
    }

    if (first->process_id != second->process_id) {
        return false;
    }

    return g_ascii_strcasecmp(first->application_name, second->application_name) == 0;
}

bool
focused_application_check_owns_focus(
    const struct compositor_window_tree *tree,
    int                                  process_id,
    const char                          *application_name,
    const char                          *proc_directory
)
{
    const struct compositor_window *focused_window = find_focused_window(tree);

    if (focused_window == NULL) {
        return false;
    }

    const struct compositor_window
        *sender_window = process_window_lookup_find(tree, process_id, application_name, proc_directory);

    if (sender_window == NULL) {
        return false;
    }

    return belong_to_one_application(sender_window, focused_window);
}

struct tree_request {
    focused_application_check_tree_callback callback;
    void                                   *user_data;
};

/* NULL when the connection broke or the reply is no tree. */
static struct compositor_window_tree *
parse_tree(
    JsonNode *reply_payload
)
{
    if (reply_payload == NULL) {
        return NULL;
    }

    return compositor_window_tree_parse(reply_payload);
}

static void
handle_window_tree(
    JsonNode *reply_payload,
    void     *user_data
)
{
    struct tree_request           *request = user_data;
    struct compositor_window_tree *tree    = parse_tree(reply_payload);

    request->callback(tree, request->user_data);

    if (tree != NULL) {
        compositor_window_tree_destroy(tree);
    }

    g_free(request);
}

void
focused_application_check_read_tree(
    struct compositor_ipc_client           *client,
    focused_application_check_tree_callback callback,
    void                                   *user_data
)
{
    struct tree_request *request = g_new0(struct tree_request, 1);

    *request = (struct tree_request){.callback = callback, .user_data = user_data};

    compositor_ipc_client_send_request(client, COMPOSITOR_IPC_REQUEST_GET_WINDOW_TREE, NULL, handle_window_tree, request);
}
