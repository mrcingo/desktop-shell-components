#ifndef WORKSPACE_WINDOW_BAR_SETTINGS_H
#define WORKSPACE_WINDOW_BAR_SETTINGS_H

#include <stdbool.h>

#include "tab-groups.h"

/** Settings from bar.ini.
 *
 * Every one is optional; see bar.ini in the shipped examples for the
 * defaults.
 */
enum workspace_window_bar_click_action {
    WORKSPACE_WINDOW_BAR_CLICK_FOCUSES,
    WORKSPACE_WINDOW_BAR_CLICK_CLOSES,
    WORKSPACE_WINDOW_BAR_CLICK_DOES_NOTHING,
    WORKSPACE_WINDOW_BAR_CLICK_OPENS_MENU,
};

enum {
    WORKSPACE_WINDOW_BAR_MOUSE_BUTTON_COUNT = 3, // left, middle, right
};

struct workspace_window_bar_settings {
    bool  is_enabled;
    bool  is_at_top;
    int   height;       // 0 matches sway's top bar
    char *label_format; // see label.h
    bool  follows_sway_bar;
    bool  lists_every_workspace;     // otherwise only the workspace shown on the bar's monitor
    bool  shows_tabs;                // browser-like tabs, grouped by shared screen; otherwise buttons
    bool  shows_close_buttons;       // on each tab
    bool  keeps_opening_order;       // windows never move; otherwise grouped by workspace and shared screen
    bool  hides_when_empty;          // the bar takes no space while it lists no window
    bool  shows_fullscreen_strip;    // a fullscreen window, which has no title bar, is named in a strip at the top
    char *fullscreen_label_format;   // see label.h

    enum window_tab_strip_listing listing; // every window, or only those without a title bar, or fullscreen ones

    enum workspace_window_bar_click_action click_actions[WORKSPACE_WINDOW_BAR_MOUSE_BUTTON_COUNT];
};

/** Loads the settings.
 *
 * \param override_path the --config file, or NULL for the usual places
 * \return the settings; free them with workspace_window_bar_settings_destroy()
 */
struct workspace_window_bar_settings *workspace_window_bar_settings_load(const char *override_path);

/** Frees the settings. NULL is ignored. */
void workspace_window_bar_settings_destroy(struct workspace_window_bar_settings *settings);

#endif
