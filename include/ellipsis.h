#ifndef TEXT_ELLIPSIS_TRUNCATION_H
#define TEXT_ELLIPSIS_TRUNCATION_H

#include <stddef.h>

/** Shortens text to at most maximum_characters characters (not bytes).
 *
 * Invalid UTF-8 is repaired first, so the result is always valid.
 *
 * \param text               the text to shorten
 * \param maximum_characters the most characters the result may have
 * \return the text, ending in "..." when anything was cut; free it with g_free()
 */
char *text_ellipsis_truncate(const char *text, size_t maximum_characters);

#endif
