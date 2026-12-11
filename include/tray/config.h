#ifndef TRAY_CLICK_WINDOW_FOCUS_SETTINGS_H
#define TRAY_CLICK_WINDOW_FOCUS_SETTINGS_H

#include <stdbool.h>

/** Settings from tray.ini.
 *
 * Every one is optional; see tray.ini in the shipped examples for the
 * defaults.
 */

struct tray_click_window_focus_settings {
    bool is_enabled;
    int  second_attempt_milliseconds; // 0 for none
};

/** Loads the settings.
 *
 * \param override_path the --config file, or NULL for the usual places
 * \return the settings; free them with tray_click_window_focus_settings_destroy()
 */
struct tray_click_window_focus_settings *tray_click_window_focus_settings_load(const char *override_path);

/** Frees settings. NULL is ignored. */
void tray_click_window_focus_settings_destroy(struct tray_click_window_focus_settings *settings);

#endif
