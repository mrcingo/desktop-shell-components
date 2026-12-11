#ifndef WINDOW_TITLE_FORMAT_COMMAND_H
#define WINDOW_TITLE_FORMAT_COMMAND_H

#include <stdbool.h>
#include <stdint.h>

#include "tree.h"

/** The compositor command that sets one window's title bar text.
 *
 * Such as
 *
 *   [con_id=7] title_format "~/Programming <span alpha='60%'>(4123)</span>"
 *
 * The format mixes the compositor's own placeholders (%title, %app_id, ...),
 * which it fills in itself, with those of label.h: {title},
 * {name}, {pid} and {workspace} are filled in here, escaped for Pango markup.
 */

/** Returns whether format can be quoted in a command.
 *
 * The compositor keeps backslashes inside quotes, so a format can only be
 * quoted if it lacks one of the two quote characters and does not end in
 * a backslash.
 */
bool window_title_format_can_be_quoted(const char *format);

/** Fills in the placeholders of a format.
 *
 * \param format     the title format
 * \param window     the window whose name, process ID and workspace fill it in
 * \param title_text the text for {title}
 * \return the expanded text; free it with g_free()
 */
char *window_title_format_expand(const char *format, const struct compositor_window *window, const char *title_text);

/** Builds the command that gives a window its title bar text.
 *
 * \param format        the title format expanded_text came from
 * \param container_id  the window
 * \param expanded_text the text, from window_title_format_expand()
 * \return the command, or NULL if the format cannot be quoted; free it with g_free()
 */
char *window_title_format_command_build(const char *format, int64_t container_id, const char *expanded_text);

#endif
