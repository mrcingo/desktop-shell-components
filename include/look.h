#ifndef COMPOSITOR_MATCHED_APPEARANCE_H
#define COMPOSITOR_MATCHED_APPEARANCE_H

#include <stdbool.h>

#include <gdk/gdk.h>

#include "ipc.h"

/** Makes a program look like the rest of the desktop.
 *
 * Applies the program's style sheets plus, when wanted, the colors and font
 * of the user's sway bar, without any configuration. Call refresh after
 * sway reloads its configuration.
 *
 * Destroy before the IPC client, within the same main loop iteration.
 */

struct compositor_matched_appearance;

/** Loads the program's style sheets.
 *
 * \param display                   the display to style
 * \param client                    the compositor IPC client to read the bar with;
 *                                  not owned, must outlive the appearance
 * \param data_directory            the directory of the shipped style sheets
 * \param program_name              the program, as in PROGRAM.css
 * \param style_sheet_override_path the --style file that replaces the
 *                                  program's own sheet, or NULL
 * \return the appearance; free it with compositor_matched_appearance_destroy()
 */
struct compositor_matched_appearance *compositor_matched_appearance_create(
    GdkDisplay                   *display,
    struct compositor_ipc_client *client,
    const char                   *data_directory,
    const char                   *program_name,
    const char                   *style_sheet_override_path
);

/** Frees appearance. NULL is ignored. */
void compositor_matched_appearance_destroy(struct compositor_matched_appearance *appearance);

/** Re-reads every style sheet and, when following the bar, the bar's look.
 *
 * \param appearance       the appearance
 * \param follows_sway_bar whether to take the sway bar's colors and font
 */
void compositor_matched_appearance_refresh(struct compositor_matched_appearance *appearance, bool follows_sway_bar);

#endif
