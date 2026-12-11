#ifndef COMPOSITOR_OUTPUT_LIST_H
#define COMPOSITOR_OUTPUT_LIST_H

#include <stdbool.h>
#include <stddef.h>

#include <json-glib/json-glib.h>

/** The monitors that are switched on.
 *
 * Read from the compositor's reply to a GET_OUTPUTS request (see
 * sway-ipc(7)). Positions and sizes are in the compositor's layout
 * coordinates, after scaling and rotation.
 */

struct compositor_listed_output {
    char *connector_name; // "HDMI-A-1"
    char *identity;       // "make model serial", unique within the list
    char *display_name;   // "Built-in screen" or "BenQ GW2480L", for people
    int   x;
    int   y;
    int   width;
    int   height;
    int   mode_width; // pixels of the current mode
    int   mode_height;
};

struct compositor_output_list {
    struct compositor_listed_output *outputs;
    size_t                           count;
};

/** Reads the monitors from a GET_OUTPUTS reply.
 *
 * Skips switched-off monitors and entries without a valid name or size.
 *
 * \param reply_payload the parsed reply
 * \return the list, never NULL; free with compositor_output_list_destroy()
 */
struct compositor_output_list *compositor_output_list_from_reply(JsonNode *reply_payload);

/** Copies list. Free the copy with compositor_output_list_destroy(). */
struct compositor_output_list *compositor_output_list_copy(const struct compositor_output_list *list);

/** Frees list. NULL is ignored. */
void compositor_output_list_destroy(struct compositor_output_list *list);

/** Tells whether two lists hold the same monitors.
 *
 * Same monitors, in the same order, at the same places and sizes.
 *
 * \param first  a list, or NULL
 * \param second a list, or NULL
 * \return true when equal; NULL equals only NULL
 */
bool compositor_output_list_equal(const struct compositor_output_list *first, const struct compositor_output_list *second);

/** Finds a monitor by identity.
 *
 * \param list     the list
 * \param identity "make model serial"
 * \return the monitor, or NULL when no monitor has that identity
 */
const struct compositor_listed_output *
compositor_output_list_find_identity(const struct compositor_output_list *list, const char *identity);

/** Finds a monitor by connector name.
 *
 * \param list           the list
 * \param connector_name such as "HDMI-A-1"
 * \return the monitor, or NULL when no monitor has that connector name
 */
const struct compositor_listed_output *
compositor_output_list_find_connector(const struct compositor_output_list *list, const char *connector_name);

#endif
