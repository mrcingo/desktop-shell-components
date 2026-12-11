#ifndef THEME_PALETTE_H
#define THEME_PALETTE_H

#include <stdbool.h>

/** The established look as plain values, for writing other programs' style files.
 *
 * The shared theme's seven colors and the font. Starts from the shipped
 * defaults; the sway bar and the user's theme.css override them. Needs no
 * toolkit.
 */

struct palette_color {
    double red; // 0 to 1
    double green;
    double blue;
    double alpha;
};

enum theme_palette_role {
    THEME_PALETTE_BACKGROUND,
    THEME_PALETTE_TEXT,
    THEME_PALETTE_SECONDARY_TEXT,
    THEME_PALETTE_ACCENT,
    THEME_PALETTE_ACCENT_TEXT,
    THEME_PALETTE_BORDER,
    THEME_PALETTE_URGENT,
    THEME_PALETTE_ROLE_COUNT,
};

struct theme_palette {
    struct palette_color colors[THEME_PALETTE_ROLE_COUNT];
    char                *font_family; // never NULL
    int                  font_size;   // points
};

/** Creates the shipped defaults, matching sway's default bar.
 *
 * \return the palette; free with theme_palette_destroy()
 */
struct theme_palette *theme_palette_create_default(void);

/** Frees palette. NULL is ignored. */
void theme_palette_destroy(struct theme_palette *palette);

/** Parses a color as sway writes it.
 *
 * \param text  "#rgb", "#rrggbb" or "#rrggbbaa"
 * \param color receives the color
 * \return false for anything else
 */
bool palette_color_parse(const char *text, struct palette_color *color);

/** Formats a color.
 *
 * \param color the color
 * \return "#rrggbb", or "rgba(r, g, b, a)" when not opaque; free with g_free()
 */
char *palette_color_format(struct palette_color color);

/** Mixes two colors.
 *
 * \param first    the color at fraction 0
 * \param second   the color at fraction 1
 * \param fraction how much of second, 0 to 1
 * \return the mixed color
 */
struct palette_color palette_color_mix(struct palette_color first, struct palette_color second, double fraction);

/** The color with its alpha replaced by alpha. */
struct palette_color palette_color_with_alpha(struct palette_color color, double alpha);

/** Computes the relative luminance of a color.
 *
 * \param color the color
 * \return 0 for black to 1 for white
 */
double palette_color_luminance(struct palette_color color);

/** Sets one of the palette's colors from text.
 *
 * \param palette the palette
 * \param role    the color to set
 * \param text    the color as palette_color_parse() reads it, or NULL
 * \return false, leaving the color unchanged, when text is NULL or not a color
 */
bool theme_palette_set_color(struct theme_palette *palette, enum theme_palette_role role, const char *text);

/** Sets the palette's font from a Pango-style description.
 *
 * \param palette     the palette
 * \param description such as "Monaspace Neon 10" or "pango:Monaspace Neon 10";
 *                    the last word, when a number, is the size
 * \return false, changing nothing, for NULL or empty text
 */
bool theme_palette_set_font(struct theme_palette *palette, const char *description);

/** Applies color variables from a style sheet such as theme.css.
 *
 * Declarations look like "--theme-background-color: #222222;". Only plain
 * color values count; references to other colors and anything unexpected
 * are ignored.
 *
 * \param palette          the palette
 * \param style_sheet_text the style sheet's text
 */
void theme_palette_apply_variables(struct theme_palette *palette, const char *style_sheet_text);

/** Tells whether the background is dark.
 *
 * \param palette the palette
 * \return true when applications should prefer their dark variant
 */
bool theme_palette_is_dark(const struct theme_palette *palette);

#endif
