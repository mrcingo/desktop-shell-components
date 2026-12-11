#ifndef SHARED_STYLE_SHEETS_H
#define SHARED_STYLE_SHEETS_H

#include <gdk/gdk.h>

/** The style sheets of one program, as layers that each override the ones before.
 *
 * Nothing is forced: without any configuration the program looks like the
 * user's GTK theme, or like the user's sway bar when one is set.
 *
 *   1. DATA/theme.css          theme variables taken from the GTK theme
 *   2. the compositor theme           the sway bar's colors and font, if given
 *   3. DATA/PROGRAM.css or --style    the program's layout
 *   4. /etc/xdg/ds/{theme,PROGRAM}.css
 *   5. ~/.config/ds/{theme,PROGRAM}.css
 *
 * DATA is the installed data directory. Missing files are simply skipped.
 */

struct shared_style_sheets;

/** Returns the directory to read shipped style sheets from.
 *
 * \param installed_data_directory the installed data directory
 * \return $DS_DATA_DIRECTORY when set, for running from a source tree,
 *         otherwise installed_data_directory; not a copy
 */
const char *shared_style_sheets_resolve_data_directory(const char *installed_data_directory);

/** Loads every layer.
 *
 * \param display                   the display the style sheets apply to
 * \param data_directory            the directory of the shipped style sheets (DATA)
 * \param program_name              names PROGRAM.css
 * \param style_sheet_override_path replaces layer 3 when not NULL
 * \return the style sheets; free them with shared_style_sheets_destroy()
 */
struct shared_style_sheets *shared_style_sheets_create(
    GdkDisplay *display,
    const char *data_directory,
    const char *program_name,
    const char *style_sheet_override_path
);

/** Frees style_sheets. NULL is ignored. */
void shared_style_sheets_destroy(struct shared_style_sheets *style_sheets);

/** Sets layer 2 from style sheet text, or clears it with NULL. */
void shared_style_sheets_set_compositor_theme(struct shared_style_sheets *style_sheets, const char *style_sheet_text);

/** Reads every file again, picking up files created, changed or removed since. */
void shared_style_sheets_reload_files(struct shared_style_sheets *style_sheets);

#endif
