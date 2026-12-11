#ifndef WINDOW_SNAP_SETTINGS_H
#define WINDOW_SNAP_SETTINGS_H

#include <stdbool.h>

/** Settings from snap.ini.
 *
 * Every one is optional; see snap.ini in the shipped examples for the
 * defaults.
 */

struct window_snap_settings {
    bool is_enabled;
    int  edge_zone_size;        // pixels from a screen edge that snap
    int  drag_threshold;        // pixels the pointer moves before a press becomes a drag
    int  floating_border_width; // given to windows that end up floating
    int  tiled_border_width;    // given to windows that end up in the tiling
    int  preview_opacity;       // percent
    bool shows_labels;
    bool follows_sway_bar;
    bool removes_redundant_groups; // tab groups holding only another group
    bool fits_new_windows;         // new windows bigger than the screen are shrunk to it
    bool cascades_new_windows;     // new windows over another one move down and right
    bool brings_back_windows;      // windows whose title bar cannot be reached come back
};

/** Loads the settings from snap.ini.
 *
 * \param override_path the --config file, or NULL
 * \return the settings; free with window_snap_settings_destroy()
 */
struct window_snap_settings *window_snap_settings_load(const char *override_path);

/** Frees settings. NULL is ignored. */
void window_snap_settings_destroy(struct window_snap_settings *settings);

#endif
