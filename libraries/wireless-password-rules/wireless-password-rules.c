#include <string.h>

#include "wireless-password-rules.h"

enum {
    SHORTEST_PASSPHRASE_LENGTH = 8,
    LONGEST_PASSPHRASE_LENGTH  = 63,
    HEXADECIMAL_KEY_LENGTH     = 64,
    LONGEST_ANY_PASSWORD       = 1024, // WPA3 allows more than anybody types
};

static const char *const problem_descriptions[] = {
    [WIRELESS_PASSWORD_ACCEPTABLE]          = "",
    [WIRELESS_PASSWORD_EMPTY]               = "Type the network's password",
    [WIRELESS_PASSWORD_TOO_SHORT]           = "The password needs at least 8 characters",
    [WIRELESS_PASSWORD_TOO_LONG]            = "The password is too long",
    [WIRELESS_PASSWORD_UNTYPABLE_CHARACTER] = "The password can only hold letters, digits and symbols",
};

const char *
wireless_password_problem_describe(
    enum wireless_password_problem problem
)
{
    if ((size_t)problem >= G_N_ELEMENTS(problem_descriptions)) {
        return "";
    }

    return problem_descriptions[problem];
}

static bool
is_hexadecimal_key(
    const char *password
)
{
    if (strlen(password) != HEXADECIMAL_KEY_LENGTH) {
        return false;
    }

    return strspn(password, "0123456789abcdefABCDEF") == HEXADECIMAL_KEY_LENGTH;
}

static bool
is_printable_ascii_character(
    unsigned char character
)
{
    if (character < ' ') {
        return false;
    }

    return character <= '~';
}

static bool
is_printable_ascii(
    const char *password
)
{
    for (const char *character = password; *character != '\0'; character++) {
        if (!is_printable_ascii_character((unsigned char)*character)) {
            return false;
        }
    }

    return true;
}

static enum wireless_password_problem
check_passphrase_length(
    size_t length
)
{
    if (length < SHORTEST_PASSPHRASE_LENGTH) {
        return WIRELESS_PASSWORD_TOO_SHORT;
    }

    if (length > LONGEST_PASSPHRASE_LENGTH) {
        return WIRELESS_PASSWORD_TOO_LONG;
    }

    return WIRELESS_PASSWORD_ACCEPTABLE;
}

static enum wireless_password_problem
check_passphrase(
    const char *password
)
{
    enum wireless_password_problem length_problem = check_passphrase_length(strlen(password));

    if (is_hexadecimal_key(password)) {
        return WIRELESS_PASSWORD_ACCEPTABLE;
    }

    if (length_problem != WIRELESS_PASSWORD_ACCEPTABLE) {
        return length_problem;
    }

    return is_printable_ascii(password) ? WIRELESS_PASSWORD_ACCEPTABLE : WIRELESS_PASSWORD_UNTYPABLE_CHARACTER;
}

static enum wireless_password_problem
check_any_password(
    const char *password
)
{
    if (strlen(password) > LONGEST_ANY_PASSWORD) {
        return WIRELESS_PASSWORD_TOO_LONG;
    }

    return WIRELESS_PASSWORD_ACCEPTABLE;
}

static bool
is_empty_password(
    const char *password
)
{
    if (password == NULL) {
        return true;
    }

    return password[0] == '\0';
}

/* Networks without a password accept anything: nothing is sent. */
enum wireless_password_problem
wireless_password_check(
    enum wireless_network_security security,
    const char                    *password
)
{
    if (!wireless_network_security_asks_for_password(security)) {
        return WIRELESS_PASSWORD_ACCEPTABLE;
    }

    if (is_empty_password(password)) {
        return WIRELESS_PASSWORD_EMPTY;
    }

    if (security == WIRELESS_NETWORK_SECURITY_PERSONAL) {
        return check_passphrase(password);
    }

    return check_any_password(password);
}
