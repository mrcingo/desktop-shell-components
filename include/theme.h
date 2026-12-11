#ifndef ESTABLISHED_THEME_READING_H
#define ESTABLISHED_THEME_READING_H

#include <glib.h>

#include "bar-look.h"
#include "palette.h"

/** The established look as this project's components show it.
 *
 * The shipped defaults, then the sway bar's colors and font, then the user's
 * own theme.css, each overriding the one before.
 */

/** Reads the established look.
 *
 * \param compositor_socket_path the compositor's IPC socket; may be NULL or name nothing
 * \param user_style_sheet_path  the user's theme.css; may be NULL or name nothing
 * \param timeout_milliseconds   how long to wait for the bar at most, then carry on without it
 * \return the palette, never NULL; free it with theme_palette_destroy()
 */
struct theme_palette *
established_theme_read(const char *compositor_socket_path, const char *user_style_sheet_path, guint timeout_milliseconds);

/** Applies the bar's colors and font to palette; fields the bar does not set stay. */
void established_theme_apply_bar_appearance(struct theme_palette *palette, const struct compositor_bar_appearance *appearance);

#endif
