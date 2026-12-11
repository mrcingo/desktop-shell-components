#ifndef DISPLAY_BACKLIGHT_LEVEL_H
#define DISPLAY_BACKLIGHT_LEVEL_H

#include <stdbool.h>

/** The screen's backlight, from the kernel's backlight class.
 *
 * Reads the level of /sys/class/backlight/DEVICE as a percentage, and
 * changes it when the file is writable without extra privileges.
 */
struct display_backlight;

/** Finds the first backlight device.
 *
 * \param backlight_class_directory the folder to search, such as /sys/class/backlight
 * \return the backlight, or NULL if there is none; free it with display_backlight_destroy()
 */
struct display_backlight *display_backlight_find(const char *backlight_class_directory);

/** Frees the backlight. NULL is ignored. */
void display_backlight_destroy(struct display_backlight *backlight);

/** Reads the level.
 *
 * \param backlight the backlight
 * \return 0 to 100, or -1 if the level cannot be read
 */
int display_backlight_read_percent(const struct display_backlight *backlight);

/** Tells whether the level can be changed without extra privileges. */
bool display_backlight_is_writable(const struct display_backlight *backlight);

/** Sets the level.
 *
 * Never turns the backlight fully off: the lowest level set is 1.
 *
 * \param backlight the backlight
 * \param percent   the new level, 0 to 100
 * \return false when the level could not be written
 */
bool display_backlight_set_percent(const struct display_backlight *backlight, int percent);

#endif
