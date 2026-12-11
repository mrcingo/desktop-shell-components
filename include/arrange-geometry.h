#ifndef DISPLAY_ARRANGEMENT_GEOMETRY_H
#define DISPLAY_ARRANGEMENT_GEOMETRY_H

#include <stddef.h>

/** Where monitors sit next to each other, in the compositor's layout coordinates.
 *
 * Monitors never overlap and always touch along a good part of an edge, so
 * the pointer crosses from one to the other where people expect, as in the
 * display settings of Windows.
 */
struct display_rectangle {
    int x;
    int y;
    int width;
    int height;
};

/** Finds where a dragged monitor lands when dropped at wished_x, wished_y.
 *
 * It lands next to one of the others, overlapping none, as close to the
 * wished place as possible. Within snap_distance its edges and center line
 * up with the monitor it touches. The other monitors stay where they are.
 * With no other monitor, or no free place, it stays where it was.
 *
 * \param displays      every monitor at its current place
 * \param display_count the number of displays
 * \param dragged_index the index of the dragged monitor in displays
 * \param wished_x      where the dragged monitor was dropped, left edge
 * \param wished_y      where the dragged monitor was dropped, top edge
 * \param snap_distance the distance within which edges and centers line up
 * \param snapped_x     receives the left edge where it lands
 * \param snapped_y     receives the top edge where it lands
 */
void display_arrangement_snap_dragged_display(
    const struct display_rectangle *displays,
    size_t                          display_count,
    size_t                          dragged_index,
    int                             wished_x,
    int                             wished_y,
    int                             snap_distance,
    int                            *snapped_x,
    int                            *snapped_y
);

/** Places the monitors left to right in their current order, top edges in line, without gaps.
 *
 * \param displays      the monitors, moved in place
 * \param display_count the number of displays
 */
void display_arrangement_place_side_by_side(struct display_rectangle *displays, size_t display_count);

/** Shifts every monitor so the arrangement starts at 0,0.
 *
 * \param displays      the monitors, moved in place
 * \param display_count the number of displays
 */
void display_arrangement_move_to_origin(struct display_rectangle *displays, size_t display_count);

#endif
