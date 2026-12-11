#ifndef WINDOW_SWITCHER_SETTINGS_H
#define WINDOW_SWITCHER_SETTINGS_H

#include <stdbool.h>

/** Settings from switch.ini.
 *
 * Every one is optional; see switch.ini in the shipped examples for the
 * defaults.
 */

struct window_switcher_settings {
    bool  includes_all_workspaces; // false: only the focused workspace
    bool  orders_by_recent_focus;  // false: in layout order
    bool  shows_previews;
    int   maximum_preview_width;
    char *label_format; // see label.h
    bool  follows_sway_bar;
    bool  groups_snapped_windows; // windows snapped side by side share one entry
};

/** Loads the settings.
 *
 * \param override_path the --config file, or NULL for the usual places
 * \return the settings; free them with window_switcher_settings_destroy()
 */
struct window_switcher_settings *window_switcher_settings_load(const char *override_path);

/** Frees settings. NULL is ignored. */
void window_switcher_settings_destroy(struct window_switcher_settings *settings);

#endif
