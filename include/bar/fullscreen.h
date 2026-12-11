#ifndef WORKSPACE_WINDOW_BAR_FULLSCREEN_STRIP_H
#define WORKSPACE_WINDOW_BAR_FULLSCREEN_STRIP_H

#include <gtk/gtk.h>

/** A slim strip that names a fullscreen window as its title bar would.
 *
 * It lies along the top of one monitor, over the fullscreen window. Clicks
 * go through to the window.
 */
struct workspace_window_bar_fullscreen_strip;

/** Creates the strip, hidden.
 *
 * \param application the application that owns the strip's window
 * \param monitor     the monitor the strip lies on
 * \return the strip; free it with workspace_window_bar_fullscreen_strip_destroy()
 */
struct workspace_window_bar_fullscreen_strip *
workspace_window_bar_fullscreen_strip_create(GtkApplication *application, GdkMonitor *monitor);

/** Frees the strip. NULL is ignored. */
void workspace_window_bar_fullscreen_strip_destroy(struct workspace_window_bar_fullscreen_strip *strip);

/** Shows label, or hides the strip.
 *
 * \param strip the strip
 * \param label the text to show, or NULL to hide the strip
 */
void workspace_window_bar_fullscreen_strip_show_label(struct workspace_window_bar_fullscreen_strip *strip, const char *label);

#endif
