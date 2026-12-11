#ifndef LOGIN_DAEMON_CONVERSATION_H
#define LOGIN_DAEMON_CONVERSATION_H

#include <stdbool.h>

/** A login attempt with the greetd login daemon.
 *
 * Creates a session for a user, answers the questions PAM asks, then starts
 * the chosen session. Each attempt uses its own connection, and the
 * conversation can be reused once an attempt has finished.
 */

enum login_attempt_result {
    LOGIN_ATTEMPT_SUCCEEDED,
    LOGIN_ATTEMPT_FAILED,
    LOGIN_ATTEMPT_CANCELLED,
};

/** What happens during an attempt.
 *
 * Called from the GLib main loop. The callbacks may start, answer or cancel
 * attempts, but must not destroy the conversation.
 */
struct login_daemon_conversation_handler {
    /** A question from PAM; answer it with login_daemon_conversation_answer_question(). */
    void (*handle_question)(void *user_data, const char *question_text, bool answer_is_secret);

    /** An informational or error message from PAM. */
    void (*handle_message)(void *user_data, const char *message_text, bool is_error);

    /** The attempt is over; failure_text is set for failures only. */
    void (*handle_attempt_finished)(void *user_data, enum login_attempt_result result, const char *failure_text);
};

struct login_daemon_conversation;

/** Creates a conversation; it connects only when an attempt starts.
 *
 * \param socket_path the login daemon's socket
 * \param handler     the callbacks; not copied, must outlive the conversation
 * \param user_data   passed to every callback
 * \return the conversation; free it with login_daemon_conversation_destroy()
 */
struct login_daemon_conversation *login_daemon_conversation_create(
    const char                                     *socket_path,
    const struct login_daemon_conversation_handler *handler,
    void                                           *user_data
);

/** Frees conversation. NULL is ignored. */
void login_daemon_conversation_destroy(struct login_daemon_conversation *conversation);

/** Starts a login attempt.
 *
 * \param conversation        the conversation
 * \param username            the user to log in
 * \param password            answers the first secret question only; every
 *                            other question goes to the handler
 * \param session_command     the session's command and arguments, NULL-terminated
 * \param session_environment environment for the session, "NAME=value", NULL-terminated
 * \return false if an attempt is already running
 */
bool login_daemon_conversation_start_attempt(
    struct login_daemon_conversation *conversation,
    const char                       *username,
    const char                       *password,
    char *const                      *session_command,
    char *const                      *session_environment
);

/** Answers the waiting question. Does nothing unless a question is waiting. */
void login_daemon_conversation_answer_question(struct login_daemon_conversation *conversation, const char *answer);

/** Abandons the attempt.
 *
 * Politely while a question waits, otherwise by closing the connection,
 * which the daemon treats as a cancel. Does nothing once the session is
 * being started.
 */
void login_daemon_conversation_cancel_attempt(struct login_daemon_conversation *conversation);

#endif
