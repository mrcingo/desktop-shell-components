#ifndef DISPLAY_ARRANGEMENT_SETTINGS_H
#define DISPLAY_ARRANGEMENT_SETTINGS_H

#include <stdbool.h>

/*
 * Settings from display-arrangement.ini, shared by the display arrangement
 * editor and the program that restores locked arrangements. Every one is
 * optional; the shipped display-arrangement.ini lists the defaults.
 */

struct display_arrangement_settings {
    bool restores_locked_arrangements;   // put monitors back where they were locked; false restores nothing
    bool restores_unlocked_arrangements; // also where they were last put in the editor, as Windows does
    int  snap_distance;                  // pixels on screen within which edges line up while dragging
    bool follows_sway_bar;               // the editor takes the bar's colors and font
};

/* override_path is the --config file, or NULL. Never returns NULL. */
struct display_arrangement_settings *display_arrangement_settings_load(const char *override_path);

void display_arrangement_settings_destroy(struct display_arrangement_settings *settings);

#endif
