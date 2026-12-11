#ifndef WINDOW_TITLE_FORMAT_SETTINGS_H
#define WINDOW_TITLE_FORMAT_SETTINGS_H

#include <stdbool.h>

/** Settings from title.ini.
 *
 * Every one is optional; see title.ini in the shipped examples for the
 * defaults.
 */

struct window_title_format_settings {
    bool  is_enabled;
    char *title_format;                 // see title-command.h; always quotable
    int   maximum_title_characters;     // 0 for no limit
    bool  fits_title_bar;               // shorten titles so the whole text shows
    bool  gives_every_window_title_bar; // also to windows that draw their own
};

/** Loads the settings.
 *
 * \param override_path the --config file, or NULL for the usual places
 * \return the settings; free them with window_title_format_settings_destroy()
 */
struct window_title_format_settings *window_title_format_settings_load(const char *override_path);

/** Frees settings. NULL is ignored. */
void window_title_format_settings_destroy(struct window_title_format_settings *settings);

#endif
