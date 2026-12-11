#ifndef WINDOW_SCREENSHOT_CAPTURING_H
#define WINDOW_SCREENSHOT_CAPTURING_H

#include <stdbool.h>

#include <gdk/gdk.h>

/** Screenshots of one window, as Alt+Print Screen takes them on Windows.
 *
 * The window's own content at full size, captured from the compositor (see
 * capture.h), so windows on top of it and menus never show. The picture
 * goes to the clipboard and into a PNG file, as the options say. Nothing is
 * shown on screen; failures go to the log.
 */

struct window_screenshot_options {
    bool        copies_to_clipboard;
    bool        saves_file;
    const char *folder; // NULL or empty for Pictures/Screenshots; see shot-name.h
};

struct window_screenshot_capturing;

/** Prepares for taking screenshots.
 *
 * The clipboard belongs to the display, so the caller should keep running
 * while it may be pasted.
 *
 * \param display the display whose clipboard receives the pictures
 * \return the capturing; free with window_screenshot_capturing_destroy()
 */
struct window_screenshot_capturing *window_screenshot_capturing_create(GdkDisplay *display);

/** Frees capturing, dropping unfinished screenshots. NULL is ignored. */
void window_screenshot_capturing_destroy(struct window_screenshot_capturing *capturing);

/** Starts capturing a window.
 *
 * Files are only written inside the home folder.
 *
 * \param capturing          the capturing
 * \param capture_identifier the window's foreign toplevel identifier
 * \param application_name   the window's application name, used in the file name
 * \param options            where the picture goes
 * \return false when the window cannot be captured at all, such as without compositor support
 */
bool window_screenshot_capturing_take(
    struct window_screenshot_capturing     *capturing,
    const char                             *capture_identifier,
    const char                             *application_name,
    const struct window_screenshot_options *options
);

#endif
