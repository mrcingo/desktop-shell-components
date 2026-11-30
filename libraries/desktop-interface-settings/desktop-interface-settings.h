#ifndef DESKTOP_INTERFACE_SETTINGS_H
#define DESKTOP_INTERFACE_SETTINGS_H

#include <stdbool.h>

/*
 * The desktop-wide interface settings many applications follow through
 * GSettings (org.gnome.desktop.interface): the color scheme, which
 * libadwaita, the portals and Chromium-based programs read, and the font.
 * Does nothing when that schema is not installed; changes only values that
 * differ, so an unchanged theme costs no writes.
 */

/* font_name may be NULL to leave the font as it is. Returns false when the schema or its keys are missing. */
bool desktop_interface_settings_apply(bool prefers_dark, const char *font_name);

/*
 * Puts the font back to the desktop's default, but only while it is still
 * font_name, so a font the user chose since is kept. Returns false when
 * the schema or its keys are missing.
 */
bool desktop_interface_settings_restore_default_font_if_equal(const char *font_name);

#endif
