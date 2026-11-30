#ifndef BAR_ANCHORED_PANEL_PLACEMENT_H
#define BAR_ANCHORED_PANEL_PLACEMENT_H

#include <stdbool.h>

/*
 * Where a panel opened from a bar goes, as the flyouts of the Windows task
 * bar: right next to the bar, below a top bar or above a bottom one, and
 * centered under the pointer as far as the monitor's edges allow.
 */

struct bar_anchored_panel_area {
    int monitor_width;
    int monitor_height;
    int space_reserved_above; // a top bar's height, 0 without one
    int space_reserved_below; // a bottom bar's height
};

struct bar_anchored_panel_placement {
    bool opens_downward;    // true: vertical_margin is from the top edge, false: from the bottom edge
    int  vertical_margin;   // pixels
    int  horizontal_margin; // pixels from the left edge
};

/* The pointer is where the bar was clicked, in the monitor's pixels; gap is the space kept around the panel. */
struct bar_anchored_panel_placement
bar_anchored_panel_place(const struct bar_anchored_panel_area *area, int pointer_x, int pointer_y, int panel_width, int gap);

#endif
