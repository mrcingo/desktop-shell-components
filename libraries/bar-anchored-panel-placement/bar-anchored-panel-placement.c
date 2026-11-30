#include "bar-anchored-panel-placement.h"

static int
clamp_between(
    int value,
    int lowest,
    int highest
)
{
    if (value > highest) {
        value = highest;
    }

    if (value < lowest) {
        value = lowest;
    }

    return value;
}

/* A panel wider than the monitor starts at its left edge. */
static int
place_horizontally(
    const struct bar_anchored_panel_area *area,
    int                                   pointer_x,
    int                                   panel_width,
    int                                   gap
)
{
    int rightmost = area->monitor_width - panel_width - gap;

    if (rightmost < gap) {
        return 0;
    }

    return clamp_between(pointer_x - panel_width / 2, gap, rightmost);
}

/* A click in the upper half came from a top bar. */
struct bar_anchored_panel_placement
bar_anchored_panel_place(
    const struct bar_anchored_panel_area *area,
    int                                   pointer_x,
    int                                   pointer_y,
    int                                   panel_width,
    int                                   gap
)
{
    bool opens_downward = pointer_y < area->monitor_height / 2;
    int  reserved_space = opens_downward ? area->space_reserved_above : area->space_reserved_below;

    return (struct bar_anchored_panel_placement){
        .opens_downward    = opens_downward,
        .vertical_margin   = (reserved_space > 0 ? reserved_space : 0) + gap,
        .horizontal_margin = place_horizontally(area, pointer_x, panel_width, gap),
    };
}
