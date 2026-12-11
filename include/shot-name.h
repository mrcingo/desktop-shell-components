#ifndef WINDOW_SCREENSHOT_FILE_NAMING_H
#define WINDOW_SCREENSHOT_FILE_NAMING_H

#include <glib.h>

/** Names and places for window screenshots, as Windows names them.
 *
 * Such as "Screenshot 2026-11-25 113045 - Slack.png" in Pictures/Screenshots.
 */

enum {
    WINDOW_SCREENSHOT_LONGEST_APPLICATION_NAME = 40,
};

/** Makes an application name safe for a file name.
 *
 * Keeps letters, digits, spaces, dots, dashes and underscores (others
 * become underscores), drops leading and trailing spaces, dots and
 * underscores, and keeps at most WINDOW_SCREENSHOT_LONGEST_APPLICATION_NAME
 * characters.
 *
 * \param application_name the name
 * \return the safe name, which may be empty; free with g_free()
 */
char *window_screenshot_safe_application_name(const char *application_name);

/** Builds the file name for a screenshot.
 *
 * Attempt 1 has no number, later ones end in "-2", "-3", so an existing
 * file is never replaced.
 *
 * \param taken_at         when the screenshot was taken
 * \param application_name the window's application name
 * \param attempt          1, 2, 3...
 * \return the file name; free with g_free()
 */
char *window_screenshot_file_name(GDateTime *taken_at, const char *application_name, unsigned attempt);

/** Finds the folder to save in.
 *
 * configured_folder when set ("~/" means the home folder; a relative path
 * is inside it), else pictures_folder/Screenshots, else
 * home/Pictures/Screenshots.
 *
 * \param configured_folder the folder from the settings, or NULL or empty
 * \param pictures_folder   the user's Pictures folder, or NULL
 * \param home_folder       the user's home folder
 * \return the folder; free with g_free()
 */
char *window_screenshot_resolve_folder(const char *configured_folder, const char *pictures_folder, const char *home_folder);

#endif
