#ifndef COMPOSITOR_BAR_APPEARANCE_H
#define COMPOSITOR_BAR_APPEARANCE_H

#include <json-glib/json-glib.h>

#include "ipc.h"

/** The colors and font of the user's sway bar.
 *
 * Read from sway's GET_BAR_CONFIG reply, so components can match the bar the
 * user already configured instead of bringing their own look. Every field is
 * NULL when the bar does not set it.
 */
enum {
    COMPOSITOR_BAR_TALLEST_HEIGHT = 1000, // larger heights from the reply are ignored
};

struct compositor_bar_appearance {
    char *font;                 // a Pango font description, such as "Monaspace Neon 10"
    char *background_color;     // bar background
    char *text_color;           // status line text
    char *secondary_text_color; // text of workspaces without focus
    char *accent_color;         // focused workspace background
    char *accent_text_color;    // focused workspace text
    char *border_color;         // active workspace border
    char *urgent_color;         // urgent workspace background
    int   bar_height;           // pixels; 0 when sway sizes the bar to its font
};

/** Reads the appearance from a GET_BAR_CONFIG reply.
 *
 * \param bar_configuration the parsed reply
 * \return the appearance; free it with compositor_bar_appearance_destroy()
 */
struct compositor_bar_appearance *compositor_bar_appearance_parse(JsonNode *bar_configuration);

/** Frees the appearance. NULL is ignored. */
void compositor_bar_appearance_destroy(struct compositor_bar_appearance *appearance);

/** Builds GTK CSS that sets the shared theme's variables and the font.
 *
 * \param appearance the bar's appearance
 * \return the style sheet; free it with g_free()
 */
char *compositor_bar_appearance_to_style_sheet(const struct compositor_bar_appearance *appearance);

/** Receives the bar's appearance.
 *
 * \param appearance the appearance, owned by the callback; NULL when sway has
 *                   no bar or the request failed
 * \param user_data  the user_data given to compositor_bar_appearance_request()
 */
typedef void (*compositor_bar_appearance_callback)(struct compositor_bar_appearance *appearance, void *user_data);

/** Reads the first bar's appearance.
 *
 * Sends one request for the bar names and one for its configuration.
 *
 * \param client    the compositor connection
 * \param callback  receives the appearance
 * \param user_data passed to callback
 */
void compositor_bar_appearance_request(
    struct compositor_ipc_client      *client,
    compositor_bar_appearance_callback callback,
    void                              *user_data
);

#endif
