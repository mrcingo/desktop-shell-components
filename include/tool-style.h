#ifndef UTILITY_PROGRAM_STYLE_WRITER_H
#define UTILITY_PROGRAM_STYLE_WRITER_H

#include "palette.h"

/** The established look for the small programs around sway, in their own formats.
 *
 * The lock screen's configuration (swaylock), the prompt bar's configuration
 * (swaynag) and the launcher's command line options (wmenu). Each output
 * starts with no marker; the caller adds its own first line.
 */

/** Writes the lock screen's configuration; free the result with g_free(). */
char *utility_program_style_write_lock_screen(const struct theme_palette *palette);
/** Writes the prompt bar's configuration; free the result with g_free(). */
char *utility_program_style_write_prompt_bar(const struct theme_palette *palette);

/** Builds the launcher's arguments.
 *
 * \param palette the look
 * \return "-f" "Monaspace Neon 10" "-N" "222222" ...; free them with g_strfreev()
 */
char **utility_program_style_launcher_arguments(const struct theme_palette *palette);

#endif
