#ifndef LOGIN_FORM_WIDGET_H
#define LOGIN_FORM_WIDGET_H

#include <stdbool.h>

#include <gtk/gtk.h>

/** A login form.
 *
 * Username, password, session selector, a message line and a submit
 * button. It can also ask the follow-up questions an authentication
 * service sends, such as a one-time code.
 *
 * Style sheet names: the box is #login-form-card, labels above fields have
 * .login-form-field-label, fields have .login-form-field, the message line
 * is #login-form-message (with .error for errors) and the button is
 * #login-form-submit-button.
 */

struct login_form_widget_handler {
    /** The user asked to log in with the session at session_index. */
    void (*handle_login_requested)(void *user_data, const char *username, const char *password, guint session_index);

    /** The user answered the question shown by login_form_widget_ask_question(). */
    void (*handle_answer_submitted)(void *user_data, const char *answer);

    /** The user pressed Escape during a question or a running attempt. */
    void (*handle_cancel_requested)(void *user_data);
};

struct login_form_widget;

/** Creates the form.
 *
 * \param session_names the sessions shown in the session selector, NULL-terminated
 * \param handler       the callbacks; not copied, must outlive the form
 * \param user_data     passed to every callback
 * \return the form; free it with login_form_widget_destroy()
 */
struct login_form_widget *
login_form_widget_create(const char *const *session_names, const struct login_form_widget_handler *handler, void *user_data);

/** Frees form. NULL is ignored.
 *
 * Destroy only after removing the root widget from its window.
 */
void login_form_widget_destroy(struct login_form_widget *form);

/** Returns the root widget.
 *
 * The form owns its root widget, which can move between windows.
 */
GtkWidget *login_form_widget_get_root_widget(struct login_form_widget *form);

/** Focuses the password or answer field, or the username field while it is empty and no question is shown. */
void login_form_widget_focus_next_field(struct login_form_widget *form);

/** Fills in the username, as a login screen that remembers its user does. */
void login_form_widget_fill_username(struct login_form_widget *form, const char *username);

/** Selects the session at session_index in the session selector. */
void login_form_widget_select_session(struct login_form_widget *form, guint session_index);

/** Marks an attempt as running or not: relabels the submit button and locks or unlocks the fields. */
void login_form_widget_set_busy(struct login_form_widget *form, bool is_busy);

/** Shows a question from the authentication service and focuses its answer field.
 *
 * \param form             the form
 * \param question_text    the question to show
 * \param answer_is_secret whether the answer is hidden as it is typed
 */
void login_form_widget_ask_question(struct login_form_widget *form, const char *question_text, bool answer_is_secret);

/** Shows a message on the message line.
 *
 * \param form         the form
 * \param message_text the message to show
 * \param is_error     whether the message is an error, styled with .error
 */
void login_form_widget_show_message(struct login_form_widget *form, const char *message_text, bool is_error);

/** Hides the message line. */
void login_form_widget_clear_message(struct login_form_widget *form);

/** Returns to the username and password prompt and clears any answer. */
void login_form_widget_return_to_credentials(struct login_form_widget *form);

#endif
