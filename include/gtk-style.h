#ifndef TOOLKIT_STYLE_SHEET_WRITER_H
#define TOOLKIT_STYLE_SHEET_WRITER_H

#include "palette.h"

/** Per-user style sheets that give other programs the established look.
 *
 * The GTK 3 sheet restyles whole widgets: GTK 3's own theme uses literal
 * colors, so named colors alone change little. The GTK 4 sheet only
 * defines named colors and libadwaita's color variables: a user style
 * sheet outranks every program's own, so widget rules there would also
 * restyle this project's own GTK 4 components.
 *
 * Both start with no marker; the caller adds its own first line.
 */

enum toolkit_style_sheet_font_choice {
    TOOLKIT_STYLE_SHEET_KEEPS_APPLICATION_FONTS, // programs show their own fonts
    TOOLKIT_STYLE_SHEET_SETS_ESTABLISHED_FONT,   // every widget in the palette's font
};

/** Writes the GTK 3 style sheet.
 *
 * \param palette     the colors and font to use
 * \param font_choice whether the sheet also sets the palette's font
 * \return the style sheet text; free it with g_free()
 */
char *
toolkit_style_sheet_write_version_3(const struct theme_palette *palette, enum toolkit_style_sheet_font_choice font_choice);
/** Writes the GTK 4 style sheet, which never sets a font.
 *
 * \param palette the colors to use
 * \return the style sheet text; free it with g_free()
 */
char *toolkit_style_sheet_write_version_4(const struct theme_palette *palette);

/** Makes a font family safe to put in a quoted string.
 *
 * \param font_family the font family to clean
 * \return the font family with only letters, digits, spaces, '-', '_' and
 *         '.', so it cannot break out of a quoted string; free it with g_free()
 */
char *toolkit_style_sheet_safe_font_family(const char *font_family);

#endif
