#ifndef LOGIN_DAEMON_PROTOCOL_H
#define LOGIN_DAEMON_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <glib.h>

#include "framing.h"

/** The JSON protocol of the greetd login daemon.
 *
 * See greetd-ipc(7): every message is a 32-bit native-endian payload length
 * followed by a UTF-8 JSON payload. Requests are encoded here; replies are
 * decoded here.
 */

enum {
    LOGIN_DAEMON_HEADER_SIZE          = sizeof(uint32_t),
    LOGIN_DAEMON_MAXIMUM_PAYLOAD_SIZE = 1 << 20,
};

enum login_daemon_reply_kind {
    LOGIN_DAEMON_REPLY_SUCCESS,
    LOGIN_DAEMON_REPLY_ERROR,
    LOGIN_DAEMON_REPLY_AUTHENTICATION_MESSAGE,
};

enum login_daemon_authentication_message_kind {
    LOGIN_DAEMON_MESSAGE_VISIBLE_QUESTION,
    LOGIN_DAEMON_MESSAGE_SECRET_QUESTION,
    LOGIN_DAEMON_MESSAGE_INFORMATION,
    LOGIN_DAEMON_MESSAGE_ERROR,
};

struct login_daemon_reply {
    enum login_daemon_reply_kind kind;

    enum login_daemon_authentication_message_kind message_kind;              // messages only
    bool                                          is_authentication_failure; // errors only
    char                                         *text;                      // description or message, never NULL once decoded
};

extern const struct framed_message_format login_daemon_message_format;

/** Encodes a create_session request.
 *
 * Like every request here, it is framed and ready to write, and its memory
 * is wiped when released, as an authentication response may hold a password.
 *
 * \param username the user to log in
 * \return the framed request
 */
GBytes *login_daemon_encode_create_session_request(const char *username);
/** Encodes a post_auth_message_response request, wiped when released.
 *
 * \param response the answer to the last question, such as a password
 * \return the framed request
 */
GBytes *login_daemon_encode_authentication_response(const char *response);
/** Returns a framed cancel_session request, wiped when released. */
GBytes *login_daemon_encode_cancel_session_request(void);

/** Encodes a start_session request.
 *
 * The daemon joins command with spaces and runs the result with sh -c, so
 * each argument is shell-quoted to arrive unchanged.
 *
 * \param command     the session's command and arguments, NULL-terminated
 * \param environment the session's environment, "NAME=value", NULL-terminated; may be NULL
 * \return the framed request, wiped when released
 */
GBytes *login_daemon_encode_start_session_request(char *const *command, char *const *environment);

/** Decodes a reply payload.
 *
 * \param reply          receives the reply; left zeroed on failure.
 *                       Release it with login_daemon_reply_clear()
 * \param payload        the JSON payload
 * \param payload_length the length of payload in bytes
 * \param error          set when the payload is not a valid reply
 * \return whether the payload was decoded
 */
bool login_daemon_decode_reply(struct login_daemon_reply *reply, const char *payload, size_t payload_length, GError **error);
/** Frees the reply's text and zeroes it. */
void login_daemon_reply_clear(struct login_daemon_reply *reply);

#endif
