#ifndef COMPOSITOR_KEYBOARD_LAYOUT_H
#define COMPOSITOR_KEYBOARD_LAYOUT_H

#include <json-glib/json-glib.h>

/** The active keyboard layout as the compositor names it ("Spanish").
 *
 * Read from its GET_INPUTS reply or from an input event. With several
 * keyboards, the first one that has a layout counts.
 */

/** Finds the layout in a GET_INPUTS reply.
 *
 * \param inputs_reply the reply
 * \return the layout name, or NULL when the reply lists no keyboard with a
 *         layout; free it with g_free()
 */
char *compositor_keyboard_layout_from_inputs(JsonNode *inputs_reply);

/** Finds the layout in an input event.
 *
 * \param input_event the event's payload
 * \return the layout name, or NULL unless the event reports a keyboard's
 *         layout or keymap change; free it with g_free()
 */
char *compositor_keyboard_layout_from_input_event(JsonNode *input_event);

#endif
