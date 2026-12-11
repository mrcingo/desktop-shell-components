#ifndef WORKSPACE_WINDOW_BAR_FULLSCREEN_STRIP_H
#define WORKSPACE_WINDOW_BAR_FULLSCREEN_STRIP_H

#include <gtk/gtk.h>

/*
 * A slim strip along the top of one monitor, over a fullscreen window, that
 * names the window as its title bar would. Clicks go through to the window.
 */

struct workspace_window_bar_fullscreen_strip;

/* The strip starts hidden. */
struct workspace_window_bar_fullscreen_strip *
workspace_window_bar_fullscreen_strip_create(GtkApplication *application, GdkMonitor *monitor);

void workspace_window_bar_fullscreen_strip_destroy(struct workspace_window_bar_fullscreen_strip *strip);

/* Shows label, or hides the strip when label is NULL. */
void workspace_window_bar_fullscreen_strip_show_label(struct workspace_window_bar_fullscreen_strip *strip, const char *label);

#endif
