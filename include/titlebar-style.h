#ifndef COMPOSITOR_TITLE_BAR_STYLE_H
#define COMPOSITOR_TITLE_BAR_STYLE_H

/** How the compositor draws title bars.
 *
 * Read from its configuration text (see directives.h):
 * the font and the space kept free around the text. Settings it does not set
 * keep sway's defaults.
 */

struct compositor_title_bar_style {
    char *font_description;   // for Pango, such as "Monaspace Neon 10"; never NULL
    int   horizontal_padding; // titlebar_padding, on each side
    int   border_thickness;   // titlebar_border_thickness, on each side
};

/** Reads the title bar style from the compositor's configuration text.
 *
 * \param configuration_text the compositor's configuration
 * \return the style; free it with compositor_title_bar_style_destroy()
 */
struct compositor_title_bar_style *compositor_title_bar_style_parse(const char *configuration_text);

/** Frees style. NULL is ignored. */
void compositor_title_bar_style_destroy(struct compositor_title_bar_style *style);

/** Returns the pixels left for text in a title bar title_bar_width pixels wide; never negative. */
int compositor_title_bar_style_text_space(const struct compositor_title_bar_style *style, int title_bar_width);

#endif
