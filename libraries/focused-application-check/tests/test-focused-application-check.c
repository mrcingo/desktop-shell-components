#include <sys/socket.h>
#include <unistd.h>

#include <glib/gstdio.h>

#include "compositor-ipc-message-format.h"
#include "focused-application-check.h"

static char *no_marks[] = {NULL};

static struct compositor_window *
create_window(
    int64_t     container_id,
    const char *application_name,
    int         process_id
)
{
    struct compositor_window *window = g_new0(struct compositor_window, 1);

    *window = (struct compositor_window){
        .container_id     = container_id,
        .application_name = g_strdup(application_name),
        .title            = g_strdup(""),
        .workspace_name   = g_strdup("1"),
        .process_id       = process_id,
        .marks            = g_strdupv(no_marks),
    };

    return window;
}

static void
destroy_window(
    gpointer data
)
{
    struct compositor_window *window = data;

    g_free(window->application_name);
    g_free(window->title);
    g_free(window->workspace_name);
    g_strfreev(window->marks);
    g_free(window);
}

static void
mark_focused_window(
    GPtrArray *windows,
    int64_t    focused_container_id
)
{
    for (guint i = 0; i < windows->len; i++) {
        struct compositor_window *window = g_ptr_array_index(windows, i);

        window->has_keyboard_focus = window->container_id == focused_container_id;
    }
}

/* Windows 1 to 6, see create_tree(). */
static const struct {
    const char *application_name;
    int         process_id;
} windows_to_create[] = {
    {"foot",     100},
    {"firefox",  300},
    {"Slack",    400},
    {"Slack",    400},
    {"gimp",     900},
    {"inkscape", 900},
};

/*
 * A terminal (100), a browser (300), Slack with two windows (400) and two
 * X11 programs sharing the X server's process ID (900).
 */
static struct compositor_window_tree
create_tree(
    int64_t focused_container_id
)
{
    GPtrArray *windows = g_ptr_array_new_with_free_func(destroy_window);

    for (size_t i = 0; i < G_N_ELEMENTS(windows_to_create); i++) {
        g_ptr_array_add(
            windows,
            create_window((int64_t)i + 1, windows_to_create[i].application_name, windows_to_create[i].process_id)
        );
    }

    mark_focused_window(windows, focused_container_id);

    return (struct compositor_window_tree){.all_windows = windows};
}

static void
write_process(
    const char *proc_directory,
    int         process_id,
    int         parent_id
)
{
    g_autofree char *process_directory = g_strdup_printf("%s/%d", proc_directory, process_id);
    g_autofree char *stat_path         = g_build_filename(process_directory, "stat", NULL);
    g_autofree char *stat_text         = g_strdup_printf("%d (name) S %d 1 1\n", process_id, parent_id);

    g_mkdir(process_directory, 0700);
    g_file_set_contents(stat_path, stat_text, -1, NULL);
}

/* The terminal 100 runs a shell 150, which runs notify-send 151. */
static char *
create_fake_proc_directory(void)
{
    char *proc_directory = g_dir_make_tmp("focused-application-check-XXXXXX", NULL);

    write_process(proc_directory, 100, 1);
    write_process(proc_directory, 150, 100);
    write_process(proc_directory, 151, 150);

    return proc_directory;
}

static bool
owns_focus(
    int64_t     focused_container_id,
    int         process_id,
    const char *application_name
)
{
    g_autofree char *proc_directory = create_fake_proc_directory();

    struct compositor_window_tree tree = create_tree(focused_container_id);
    bool result = focused_application_check_owns_focus(&tree, process_id, application_name, proc_directory);

    g_ptr_array_unref(tree.all_windows);

    return result;
}

static void
test_any_window_of_the_application_counts(void)
{
    g_assert_true(owns_focus(3, 400, "Slack"));
    g_assert_true(owns_focus(4, 400, "Slack"));
    g_assert_true(owns_focus(4, 0, "slack"));
}

/* A script run in a terminal notifies through it. */
static void
test_a_terminal_owns_what_it_runs(void)
{
    g_assert_true(owns_focus(1, 151, "notify-send"));
}

static void
test_other_applications_do_not_count(void)
{
    g_assert_false(owns_focus(2, 400, "Slack"));
    g_assert_false(owns_focus(3, 999, "unknown"));
    g_assert_false(owns_focus(0, 400, "Slack"));
}

/* X11 programs share the X server's process ID; only the name tells them apart. */
static void
test_x11_programs_are_told_apart_by_name(void)
{
    g_assert_false(owns_focus(6, 0, "gimp"));
    g_assert_true(owns_focus(5, 0, "gimp"));
}

/* ---- Reading the tree through a fake compositor ---- */

static const char
    window_tree[] = "{\"id\": 1, \"type\": \"root\", \"focus\": [2], \"floating_nodes\": [], \"nodes\": ["
                    " {\"id\": 2, \"type\": \"output\", \"name\": \"eDP-1\", \"focus\": [3], \"floating_nodes\": [],"
                    "  \"rect\": {\"x\": 0, \"y\": 0, \"width\": 1920, \"height\": 1080}, \"nodes\": ["
                    "  {\"id\": 3, \"type\": \"workspace\", \"name\": \"1\", \"focus\": [11], \"floating_nodes\": [],"
                    "   \"rect\": {\"x\": 0, \"y\": 0, \"width\": 1920, \"height\": 1080}, \"nodes\": ["
                    "   {\"id\": 11, \"type\": \"con\", \"name\": \"Slack | general\", \"app_id\": \"Slack\","
                    "    \"pid\": 4242, \"focused\": true, \"focus\": [], \"nodes\": [], \"floating_nodes\": []}]}]}]}";

struct fake_compositor {
    int                           compositor_socket;
    struct compositor_ipc_client *client;
    bool                          is_done;
    bool                          slack_owns_focus;
};

static void
ignore_event(
    void     *user_data,
    uint32_t  event_type,
    JsonNode *event_payload
)
{}

static void
ignore_connection_lost(
    void *user_data
)
{}

static const struct compositor_ipc_client_handler client_handler = {
    .handle_event           = ignore_event,
    .handle_connection_lost = ignore_connection_lost,
};

static void
start_fake_compositor(
    struct fake_compositor *compositor
)
{
    int sockets[2];

    g_assert_cmpint(socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets), ==, 0);

    g_autoptr(GSocket)           socket     = g_socket_new_from_fd(sockets[0], NULL);
    g_autoptr(GSocketConnection) connection = g_socket_connection_factory_create_connection(socket);

    compositor->compositor_socket = sockets[1];
    compositor->client            = compositor_ipc_client_create_for_connection(connection, &client_handler, compositor);
}

static void
let_client_send(void)
{
    for (int i = 0; i < 50; i++) {
        g_main_context_iteration(NULL, FALSE);
    }
}

static void
skip_request(
    struct fake_compositor *compositor
)
{
    uint8_t  header[COMPOSITOR_IPC_HEADER_SIZE];
    uint32_t payload_length = 0;
    uint32_t message_type   = 0;

    let_client_send();

    g_assert_cmpint(read(compositor->compositor_socket, header, sizeof(header)), ==, (ssize_t)sizeof(header));
    g_assert_true(compositor_ipc_message_format.decode_header(header, &payload_length, &message_type));
    g_assert_cmpuint(message_type, ==, COMPOSITOR_IPC_REQUEST_GET_WINDOW_TREE);
}

static void
send_tree(
    struct fake_compositor *compositor
)
{
    g_autoptr(GBytes) message = compositor_ipc_encode_message(COMPOSITOR_IPC_REQUEST_GET_WINDOW_TREE, window_tree);

    gsize       size  = 0;
    const void *bytes = g_bytes_get_data(message, &size);

    g_assert_cmpint(write(compositor->compositor_socket, bytes, size), ==, (ssize_t)size);
}

static void
record_tree(
    const struct compositor_window_tree *tree,
    void                                *user_data
)
{
    struct fake_compositor *compositor = user_data;

    compositor->is_done          = true;
    compositor->slack_owns_focus = focused_application_check_owns_focus(tree, 0, "slack", "/nonexistent");
}

static void
wait_until_done(
    struct fake_compositor *compositor
)
{
    while (!compositor->is_done) {
        g_main_context_iteration(NULL, TRUE);
    }
}

static void
answer_tree_request(
    struct fake_compositor *compositor
)
{
    skip_request(compositor);
    send_tree(compositor);
    wait_until_done(compositor);
}

static void
stop_fake_compositor(
    struct fake_compositor *compositor
)
{
    compositor_ipc_client_destroy(compositor->client);
    close(compositor->compositor_socket);
}

static void
test_the_tree_is_read_from_the_compositor(void)
{
    struct fake_compositor compositor = {0};

    start_fake_compositor(&compositor);
    focused_application_check_read_tree(compositor.client, record_tree, &compositor);
    answer_tree_request(&compositor);
    g_assert_true(compositor.slack_owns_focus);
    stop_fake_compositor(&compositor);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/focused-application-check/any-window-of-the-application-counts", test_any_window_of_the_application_counts},
    {"/focused-application-check/a-terminal-owns-what-it-runs",         test_a_terminal_owns_what_it_runs        },
    {"/focused-application-check/other-applications-do-not-count",      test_other_applications_do_not_count     },
    {"/focused-application-check/x11-programs-are-told-apart-by-name",  test_x11_programs_are_told_apart_by_name },
    {"/focused-application-check/the-tree-is-read-from-the-compositor", test_the_tree_is_read_from_the_compositor},
};

int
main(
    int   argc,
    char *argv[]
)
{
    g_test_init(&argc, &argv, NULL);

    for (size_t i = 0; i < G_N_ELEMENTS(registered_tests); i++) {
        g_test_add_func(registered_tests[i].test_path, registered_tests[i].test_function);
    }

    return g_test_run();
}
