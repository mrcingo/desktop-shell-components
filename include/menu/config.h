#ifndef WINDOW_CONTEXT_MENU_SETTINGS_H
#define WINDOW_CONTEXT_MENU_SETTINGS_H

#include <stdbool.h>

/** Settings from menu.ini.
 *
 * Every one is optional; see menu.ini in the shipped examples for the
 * defaults.
 */

struct window_context_menu_settings {
    bool is_enabled;
    bool follows_sway_bar;

    /* Screenshots: see shot.h. */
    bool  copies_screenshots;
    bool  saves_screenshots;
    char *screenshot_folder; // empty for Pictures/Screenshots
};

/** Loads the settings.
 *
 * \param override_path the --config file, or NULL
 * \return the settings; free them with window_context_menu_settings_destroy()
 */
struct window_context_menu_settings *window_context_menu_settings_load(const char *override_path);

/** Frees settings. NULL is ignored. */
void window_context_menu_settings_destroy(struct window_context_menu_settings *settings);

#endif
