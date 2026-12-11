#ifndef COMPOSITOR_CONFIGURATION_DIRECTIVES_H
#define COMPOSITOR_CONFIGURATION_DIRECTIVES_H

/** Reads settings from the compositor's configuration text.
 *
 * The text is as the GET_CONFIG reply gives it. Only top-level lines count:
 * a "font" inside "bar { ... }" belongs to the bar. Files pulled in with
 * "include" are not part of the text and are not read.
 */

/** Finds the last top-level line whose first word is directive_name.
 *
 * \param configuration_text the compositor's configuration text
 * \param directive_name     the first word of the line, such as "font"
 * \return the line's arguments, such as "pango:Monaspace Neon 10" for "font",
 *         or NULL; free it with g_free()
 */
char *compositor_configuration_find_directive(const char *configuration_text, const char *directive_name);

#endif
