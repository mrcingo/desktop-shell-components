#ifndef WINDOW_TITLE_FORMAT_SETTINGS_H
#define WINDOW_TITLE_FORMAT_SETTINGS_H

#include <stdbool.h>

/*
 * Settings from window-title-format.ini. Every one is optional; see
 * window-title-format.ini in the shipped examples for the defaults.
 */

struct window_title_format_settings {
    bool  is_enabled;
    char *title_format;                 // see window-title-format-command.h; always quotable
    int   maximum_title_characters;     // 0 for no limit
    bool  fits_title_bar;               // shorten titles so the whole text shows
    bool  gives_every_window_title_bar; // also to windows that draw their own
};

/* override_path is the --config file, or NULL. */
struct window_title_format_settings *window_title_format_settings_load(const char *override_path);

void window_title_format_settings_destroy(struct window_title_format_settings *settings);

#endif
