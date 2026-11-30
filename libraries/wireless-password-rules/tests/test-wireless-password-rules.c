#include <glib.h>

#include "wireless-password-rules.h"

static const char hexadecimal_key[] = "00112233445566778899aabbccddeeff00112233445566778899AABBCCDDEEFF";

static void
test_passphrase_lengths(void)
{
    g_assert_cmpint(wireless_password_check(WIRELESS_NETWORK_SECURITY_PERSONAL, ""), ==, WIRELESS_PASSWORD_EMPTY);
    g_assert_cmpint(wireless_password_check(WIRELESS_NETWORK_SECURITY_PERSONAL, "1234567"), ==, WIRELESS_PASSWORD_TOO_SHORT);
    g_assert_cmpint(wireless_password_check(WIRELESS_NETWORK_SECURITY_PERSONAL, "12345678"), ==, WIRELESS_PASSWORD_ACCEPTABLE);
    g_assert_cmpint(
        wireless_password_check(WIRELESS_NETWORK_SECURITY_PERSONAL, hexadecimal_key),
        ==,
        WIRELESS_PASSWORD_ACCEPTABLE
    );
}

static void
test_passphrase_characters(void)
{
    g_autofree char *too_long = g_strnfill(64, 'x');

    g_assert_cmpint(wireless_password_check(WIRELESS_NETWORK_SECURITY_PERSONAL, too_long), ==, WIRELESS_PASSWORD_TOO_LONG);
    g_assert_cmpint(
        wireless_password_check(WIRELESS_NETWORK_SECURITY_PERSONAL, "caf\xc3\xa9 1234"),
        ==,
        WIRELESS_PASSWORD_UNTYPABLE_CHARACTER
    );
    g_assert_cmpint(wireless_password_check(WIRELESS_NETWORK_SECURITY_PERSONAL, NULL), ==, WIRELESS_PASSWORD_EMPTY);
}

static void
test_other_securities(void)
{
    g_assert_cmpint(wireless_password_check(WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL, "a"), ==, WIRELESS_PASSWORD_ACCEPTABLE);
    g_assert_cmpint(wireless_password_check(WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL, ""), ==, WIRELESS_PASSWORD_EMPTY);
    g_assert_cmpint(wireless_password_check(WIRELESS_NETWORK_SECURITY_OPEN, NULL), ==, WIRELESS_PASSWORD_ACCEPTABLE);
}

static void
test_problems_are_described(void)
{
    g_assert_cmpstr(wireless_password_problem_describe(WIRELESS_PASSWORD_ACCEPTABLE), ==, "");
    g_assert_cmpstr(
        wireless_password_problem_describe(WIRELESS_PASSWORD_TOO_SHORT),
        ==,
        "The password needs at least 8 characters"
    );
    g_assert_cmpstr(wireless_password_problem_describe((enum wireless_password_problem)99), ==, "");
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/wireless-password-rules/lengths",     test_passphrase_lengths    },
    {"/wireless-password-rules/characters",  test_passphrase_characters },
    {"/wireless-password-rules/securities",  test_other_securities      },
    {"/wireless-password-rules/description", test_problems_are_described},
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
