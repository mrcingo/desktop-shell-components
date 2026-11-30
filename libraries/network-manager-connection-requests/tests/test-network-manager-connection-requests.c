#include <glib.h>

#include "network-manager-connection-requests.h"

/* A wrong Wi-Fi password ends with the device asking for secrets nobody gives. */
static void
test_missing_secrets_ask_for_password(void)
{
    g_assert_cmpint(network_connection_attempt_outcome_from_reasons(9, 0), ==, NETWORK_CONNECTION_ATTEMPT_NEEDS_PASSWORD);
    g_assert_cmpint(network_connection_attempt_outcome_from_reasons(3, 7), ==, NETWORK_CONNECTION_ATTEMPT_NEEDS_PASSWORD);
    g_assert_cmpint(network_connection_attempt_outcome_from_reasons(3, 0), ==, NETWORK_CONNECTION_ATTEMPT_FAILED);
    g_assert_cmpstr(network_connection_attempt_describe_failure(3, 7), ==, "The password is wrong");
}

static void
test_failures_are_described(void)
{
    g_assert_cmpstr(network_connection_attempt_describe_failure(3, 53), ==, "The network is out of reach");
    g_assert_cmpstr(network_connection_attempt_describe_failure(6, 0), ==, "The network did not answer");
    g_assert_cmpstr(network_connection_attempt_describe_failure(3, 0), ==, "Cannot connect to this network");
    g_assert_cmpstr(network_connection_attempt_describe_failure(999, 999), ==, "Cannot connect to this network");
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/network-manager-connection-requests/password", test_missing_secrets_ask_for_password},
    {"/network-manager-connection-requests/failures", test_failures_are_described          },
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
