#ifndef WINDOW_CONTEXT_MENU_POPOVER_H
#define WINDOW_CONTEXT_MENU_POPOVER_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "ipc.h"
#include "menu-target.h"

/** The window menu.
 *
 * The window's title and process, then close, end, force close, pause or
 * resume the process, copy details, floating, fullscreen, sticky, moving
 * the window and a screenshot of it. See menu-actions.h.
 */

struct window_context_menu_popover_handler {
    /** The menu closed and removed itself.
     *
     * Called after any chosen action ran. Optional.
     */
    void (*handle_closed)(void *user_data);
    /** Screenshot was chosen.
     *
     * Called once the menu is gone, before handle_closed. target is valid
     * only during the call. Optional: without it the item is disabled.
     */
    void (*handle_screenshot_requested)(void *user_data, const struct window_context_menu_target *target);
    /** True when the parent catches clicks outside the menu and closes it.
     *
     * The menu then does not close on its own, as the compositor would
     * otherwise swallow the click that closes it.
     */
    bool parent_handles_outside_clicks;
    /** True when the parent covers the whole monitor.
     *
     * A menu that does not fit below the pointed place then opens above it,
     * as on Windows, or is moved up just enough to fit, instead of being cut
     * at the monitor's bottom.
     */
    bool keeps_menu_inside_parent;
};

/** One open menu; it removes itself once closed. */
struct window_context_menu_popover;

/** Shows the menu.
 *
 * \param parent      the widget the menu belongs to
 * \param pointing_to the place the menu points at, in parent's coordinates
 * \param target      the window the menu acts on; ownership is taken
 * \param ipc_client  the compositor connection; not owned, must outlive the menu
 * \param handler     the callbacks and options; not copied, must outlive the menu
 * \param user_data   passed to every callback
 * \return the menu, valid until handle_closed has run or until
 *         window_context_menu_popover_stop_reporting() is called
 */
struct window_context_menu_popover *window_context_menu_popover_show(
    GtkWidget                                        *parent,
    const GdkRectangle                               *pointing_to,
    struct window_context_menu_target                *target,
    struct compositor_ipc_client                     *ipc_client,
    const struct window_context_menu_popover_handler *handler,
    void                                             *user_data
);

/** Tells the menu that the handler's owner is going away.
 *
 * The menu removes itself without reporting, and the handle must not be
 * used again.
 */
void window_context_menu_popover_stop_reporting(struct window_context_menu_popover *menu);

/** Closes the menu as a click outside would; it reports as on any close. */
void window_context_menu_popover_close(struct window_context_menu_popover *menu);

#endif
