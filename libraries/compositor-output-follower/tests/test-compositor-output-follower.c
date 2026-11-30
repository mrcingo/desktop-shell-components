#include <sys/socket.h>
#include <unistd.h>

#include <glib.h>

#include "compositor-ipc-message-format.h"
#include "compositor-output-follower.h"

static const char one_monitor_reply
    [] = "[{\"name\": \"eDP-1\", \"active\": true, \"rect\": {\"x\": 0, \"y\": 0, \"width\": 1920, \"height\": 1200}}]";

static const char two_monitors_reply
    [] = "[{\"name\": \"eDP-1\", \"active\": true, \"rect\": {\"x\": 0, \"y\": 0, \"width\": 1920, \"height\": 1200}},"
         " {\"name\": \"HDMI-A-1\", \"active\": true, \"rect\": {\"x\": 1920, \"y\": 0, \"width\": 1920, \"height\": 1080}}]";

struct follower_test_fixture {
    int    compositor_socket;
    int    change_count;
    size_t last_output_count;
    bool   is_connection_lost;
    int    reload_count;
};

static void
record_outputs(
    void                                *user_data,
    const struct compositor_output_list *outputs
)
{
    struct follower_test_fixture *fixture = user_data;

    fixture->change_count++;

    fixture->last_output_count = outputs->count;
}

static void
record_connection_lost(
    void *user_data
)
{
    struct follower_test_fixture *fixture = user_data;

    fixture->is_connection_lost = true;
}

static void
record_reload(
    void *user_data
)
{
    struct follower_test_fixture *fixture = user_data;

    fixture->reload_count++;
}

static const struct compositor_output_follower_handler recording_handler = {
    .handle_outputs_changed        = record_outputs,
    .handle_configuration_reloaded = record_reload,
    .handle_connection_lost        = record_connection_lost,
};

static void
iterate_main_context_briefly(void)
{
    for (int i = 0; i < 20; i++) {
        g_main_context_iteration(NULL, FALSE);
    }
}

static void
compositor_sends(
    struct follower_test_fixture *fixture,
    uint32_t                      message_type,
    const char                   *payload
)
{
    g_autoptr(GBytes) message = compositor_ipc_encode_message(message_type, payload);

    gsize       size  = 0;
    const void *bytes = g_bytes_get_data(message, &size);

    g_assert_cmpint(write(fixture->compositor_socket, bytes, size), ==, (ssize_t)size);
    iterate_main_context_briefly();
}

static struct compositor_output_follower *
start_follower(
    struct follower_test_fixture *fixture
)
{
    int sockets[2];

    g_assert_cmpint(socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets), ==, 0);

    fixture->compositor_socket = sockets[1];

    g_autoptr(GSocket)           socket     = g_socket_new_from_fd(sockets[0], NULL);
    g_autoptr(GSocketConnection) connection = g_socket_connection_factory_create_connection(socket);

    return compositor_output_follower_create_for_connection(connection, &recording_handler, fixture);
}

static void
compositor_answers_with(
    struct follower_test_fixture *fixture,
    const char                   *outputs_reply
)
{
    compositor_sends(fixture, COMPOSITOR_IPC_REQUEST_SUBSCRIBE_TO_EVENTS, "{\"success\": true}");
    compositor_sends(fixture, COMPOSITOR_IPC_REQUEST_GET_OUTPUTS, outputs_reply);
}

static void
stop_follower(
    struct follower_test_fixture      *fixture,
    struct compositor_output_follower *follower
)
{
    compositor_output_follower_destroy(follower);
    close(fixture->compositor_socket);
}

/* The same list again is not a change; a reload asks again and reports the reload. */
static void
compositor_repeats_then_reloads(
    struct follower_test_fixture *fixture
)
{
    compositor_sends(fixture, COMPOSITOR_IPC_EVENT_OUTPUT_CHANGED, "{\"change\": \"unspecified\"}");
    compositor_sends(fixture, COMPOSITOR_IPC_REQUEST_GET_OUTPUTS, one_monitor_reply);
    compositor_sends(fixture, COMPOSITOR_IPC_EVENT_WORKSPACE_CHANGED, "{\"change\": \"reload\"}");
    compositor_sends(fixture, COMPOSITOR_IPC_REQUEST_GET_OUTPUTS, two_monitors_reply);
}

static void
assert_two_changes_after_one_reload(
    const struct follower_test_fixture      *fixture,
    const struct compositor_output_follower *follower
)
{
    g_assert_cmpint(fixture->change_count, ==, 2);
    g_assert_cmpint(fixture->reload_count, ==, 1);
    g_assert_cmpuint(fixture->last_output_count, ==, 2);
    g_assert_cmpuint(compositor_output_follower_get_outputs(follower)->count, ==, 2);
}

static void
test_changes_are_reported_once(void)
{
    struct follower_test_fixture       fixture  = {0};
    struct compositor_output_follower *follower = start_follower(&fixture);

    compositor_answers_with(&fixture, one_monitor_reply);
    compositor_repeats_then_reloads(&fixture);
    assert_two_changes_after_one_reload(&fixture, follower);
    stop_follower(&fixture, follower);
}

/* Two events before the first reply: the second only marks that one more request is needed. */
static void
compositor_sends_events_before_replying(
    struct follower_test_fixture *fixture
)
{
    compositor_sends(fixture, COMPOSITOR_IPC_REQUEST_SUBSCRIBE_TO_EVENTS, "{\"success\": true}");
    compositor_sends(fixture, COMPOSITOR_IPC_EVENT_OUTPUT_CHANGED, "{}");
    compositor_sends(fixture, COMPOSITOR_IPC_EVENT_OUTPUT_CHANGED, "{}");
    compositor_sends(fixture, COMPOSITOR_IPC_REQUEST_GET_OUTPUTS, one_monitor_reply);
    compositor_sends(fixture, COMPOSITOR_IPC_REQUEST_GET_OUTPUTS, two_monitors_reply);
}

/* An event arriving while outputs are being asked for leads to exactly one more request. */
static void
test_events_during_a_request_are_coalesced(void)
{
    struct follower_test_fixture       fixture  = {0};
    struct compositor_output_follower *follower = start_follower(&fixture);

    compositor_sends_events_before_replying(&fixture);

    g_assert_cmpint(fixture.change_count, ==, 2);
    stop_follower(&fixture, follower);
}

/* Unanswered requests stay unread, so the compositor ends its side with shutdown() rather than a reset. */
static void
compositor_hangs_up(
    struct follower_test_fixture *fixture
)
{
    compositor_sends(fixture, COMPOSITOR_IPC_EVENT_WORKSPACE_CHANGED, "{\"change\": \"focus\"}");
    shutdown(fixture->compositor_socket, SHUT_WR);
    iterate_main_context_briefly();
}

static void
test_lost_connection_is_reported(void)
{
    struct follower_test_fixture       fixture  = {0};
    struct compositor_output_follower *follower = start_follower(&fixture);

    compositor_hangs_up(&fixture);

    g_assert_true(fixture.is_connection_lost);
    g_assert_null(compositor_output_follower_get_outputs(follower));
    stop_follower(&fixture, follower);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/compositor-output-follower/changes-reported-once", test_changes_are_reported_once            },
    {"/compositor-output-follower/coalesced-events",      test_events_during_a_request_are_coalesced},
    {"/compositor-output-follower/lost-connection",       test_lost_connection_is_reported          },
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
