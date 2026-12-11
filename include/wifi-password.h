#ifndef WIRELESS_PASSWORD_RULES_H
#define WIRELESS_PASSWORD_RULES_H

#include "wifi-list.h"

/** Whether a typed Wi-Fi password can work, checked before it is sent.
 *
 * WPA and WPA2 passwords have 8 to 63 printable ASCII characters, or are a
 * 64-digit hexadecimal key; WPA3 passwords may be anything but empty.
 */

enum wireless_password_problem {
    WIRELESS_PASSWORD_ACCEPTABLE,
    WIRELESS_PASSWORD_EMPTY,
    WIRELESS_PASSWORD_TOO_SHORT,
    WIRELESS_PASSWORD_TOO_LONG,
    WIRELESS_PASSWORD_UNTYPABLE_CHARACTER, // outside printable ASCII, which WPA2 does not allow
};

/** Checks a typed password.
 *
 * \param security the network's security
 * \param password the typed password
 * \return WIRELESS_PASSWORD_ACCEPTABLE, or what is wrong with it
 */
enum wireless_password_problem wireless_password_check(enum wireless_network_security security, const char *password);

/** Returns a short sentence for the person typing, such as "The password needs at least 8 characters". */
const char *wireless_password_problem_describe(enum wireless_password_problem problem);

#endif
