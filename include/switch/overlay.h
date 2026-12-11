#ifndef WINDOW_SWITCHER_OVERLAY_H
#define WINDOW_SWITCHER_OVERLAY_H

#include <stdbool.h>
#include <stdint.h>

#include <gtk/gtk.h>

/** The Alt+Tab overlay.
 *
 * A card in the middle of a monitor with one preview per window and the
 * selected window highlighted. While shown it holds the keyboard; releasing
 * Alt, Return or a click chooses the selected window, and Escape closes the
 * overlay without choosing.
 */

/** One window of an entry and where its preview goes.
 *
 * The position and size are shares of the entry's preview, from 0 to 1.
 */
struct window_switcher_entry_window {
    int64_t container_id;
    double  left;
    double  top;
    double  width;
    double  height;
};

/** One window, or windows snapped side by side, which are chosen together. */
struct window_switcher_entry {
    int64_t container_id; // the window chosen; for a group the one focused last

    char   *label;   // "name pid", or "name pid + name pid" for a group
    GArray *windows; // struct window_switcher_entry_window; a lone window fills 0, 0, 1, 1
};

struct window_switcher_overlay_handler {
    /** An entry was chosen.
     *
     * The overlay has already closed when this is called. container_id is
     * the entry's.
     */
    void (*handle_window_chosen)(void *user_data, int64_t container_id);
    /** The overlay closed without a choice; it has already closed when this is called. */
    void (*handle_overlay_closed)(void *user_data);
};

struct window_switcher_overlay;

/** Creates the overlay, hidden.
 *
 * \param application the application that owns the overlay window
 * \param handler     the callbacks; not copied, must outlive the overlay
 * \param user_data   passed to every callback
 * \return the overlay; free it with window_switcher_overlay_destroy()
 */
struct window_switcher_overlay *window_switcher_overlay_create(
    GtkApplication                               *application,
    const struct window_switcher_overlay_handler *handler,
    void                                         *user_data
);

/** Frees overlay. NULL is ignored. */
void window_switcher_overlay_destroy(struct window_switcher_overlay *overlay);

/** Shows the overlay.
 *
 * \param overlay        the overlay
 * \param monitor        the monitor to show it on
 * \param entries        struct window_switcher_entry; the overlay copies what it needs
 * \param selected_index the entry selected at first
 */
void window_switcher_overlay_show(
    struct window_switcher_overlay *overlay,
    GdkMonitor                     *monitor,
    GPtrArray                      *entries,
    guint                           selected_index
);

/** Returns whether the overlay is shown. */
bool window_switcher_overlay_is_visible(struct window_switcher_overlay *overlay);

/** Moves the selection by step entries, wrapping around at either end. */
void window_switcher_overlay_move_selection(struct window_switcher_overlay *overlay, int step);

/** Gets the size of one preview in device pixels, for capturing no more than is shown.
 *
 * \param overlay      the overlay
 * \param pixel_width  set to the width
 * \param pixel_height set to the height
 */
void window_switcher_overlay_get_preview_pixel_size(
    struct window_switcher_overlay *overlay,
    uint32_t                       *pixel_width,
    uint32_t                       *pixel_height
);

/** Sets whether entries show a preview, and how wide one may grow.
 *
 * \param overlay               the overlay
 * \param shows_previews        whether entries show a preview
 * \param maximum_preview_width the widest a preview may grow
 */
void window_switcher_overlay_set_preview_options(
    struct window_switcher_overlay *overlay,
    bool                            shows_previews,
    int                             maximum_preview_width
);

/** Shows preview for the window with container_id in the entries shown.
 *
 * \param overlay      the overlay
 * \param container_id the window the preview shows
 * \param preview      the captured window; not taken, the overlay keeps its own reference
 */
void window_switcher_overlay_set_preview(struct window_switcher_overlay *overlay, int64_t container_id, GdkTexture *preview);

#endif
