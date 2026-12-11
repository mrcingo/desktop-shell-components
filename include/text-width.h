#ifndef RENDERED_TEXT_WIDTH_MEASUREMENT_H
#define RENDERED_TEXT_WIDTH_MEASUREMENT_H

/** How wide text is in pixels when Pango draws it in a given font.
 *
 * Measures as the compositor draws title bars. Needs no window or display.
 */

struct rendered_text_width_measurement;

/** Creates a measurement for one font.
 *
 * \param font_description the font as Pango reads it, such as "Monaspace Neon 10"
 * \return the measurement; free it with rendered_text_width_measurement_destroy()
 */
struct rendered_text_width_measurement *rendered_text_width_measurement_create(const char *font_description);

/** Frees measurement. NULL is ignored. */
void rendered_text_width_measurement_destroy(struct rendered_text_width_measurement *measurement);

/** Measures Pango markup.
 *
 * Invalid markup is measured as the plain text it would show as.
 *
 * \param measurement the font to measure in
 * \param markup      the text, as Pango markup
 * \return the width in pixels
 */
int
rendered_text_width_measurement_measure_markup(const struct rendered_text_width_measurement *measurement, const char *markup);

#endif
