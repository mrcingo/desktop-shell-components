#ifndef FLOATING_WINDOW_ARRANGEMENT_H
#define FLOATING_WINDOW_ARRANGEMENT_H

#include <stdbool.h>

#include <glib.h>

#include "tree.h"

/** Where floating windows go, as on Windows.
 *
 * A new window bigger than the screen is shrunk to fit; a new window opening
 * exactly over another one (every terminal opens centred at the same size)
 * moves down and right in steps, the way Windows cascades; and a window whose
 * title bar cannot be reached on any monitor is brought back. Frames are
 * outer frames, title bar included, in layout pixels.
 */

/** Fits a new window's frame into the workspace area.
 *
 * \param frame          the new window's frame
 * \param workspace_area the area the frame must fit in
 * \param fitted         receives the fitted frame
 * \return false when the frame already fits
 */
bool floating_window_arrangement_fit(
    const struct compositor_rectangle *frame,
    const struct compositor_rectangle *workspace_area,
    struct compositor_rectangle       *fitted
);

/** Moves a new window's frame off the top-left corners of other windows.
 *
 * The frame moves in steps down and right, starting again at the
 * workspace's top-left corner when it would leave the area.
 *
 * \param frame          the new window's frame
 * \param workspace_area the area of the window's workspace
 * \param other_frames   the frames of the other windows (struct compositor_rectangle)
 * \param step           pixels moved down and right per step
 * \param cascaded       receives the moved frame
 * \return false when no other window shares its corner
 */
bool floating_window_arrangement_cascade(
    const struct compositor_rectangle *frame,
    const struct compositor_rectangle *workspace_area,
    const GArray                      *other_frames,
    int                                step,
    struct compositor_rectangle       *cascaded
);

/** Brings back a window whose title bar cannot be reached.
 *
 * A title bar that is not fully on any of workspace_areas with at least a
 * grip's width cannot be reached; the frame is then moved, and shrunk if
 * needed, onto the nearest area.
 *
 * \param frame            the window's frame
 * \param title_bar_height pixels of the title bar at the top of frame
 * \param workspace_areas  the areas of every monitor (struct compositor_rectangle)
 * \param brought_back     receives the moved frame
 * \return false when the title bar can be reached
 */
bool floating_window_arrangement_bring_back(
    const struct compositor_rectangle *frame,
    int                                title_bar_height,
    const GArray                      *workspace_areas,
    struct compositor_rectangle       *brought_back
);

/** Brings a window fully onto the nearest area, as Windows does when a monitor goes away.
 *
 * A window not fully on any of workspace_areas is moved, and shrunk if
 * needed, fully onto the nearest one.
 *
 * \param frame           the window's frame
 * \param workspace_areas the areas of every monitor (struct compositor_rectangle)
 * \param brought_back    receives the moved frame
 * \return false when the window already lies fully on one area
 */
bool floating_window_arrangement_bring_fully_on_screen(
    const struct compositor_rectangle *frame,
    const GArray                      *workspace_areas,
    struct compositor_rectangle       *brought_back
);

#endif
