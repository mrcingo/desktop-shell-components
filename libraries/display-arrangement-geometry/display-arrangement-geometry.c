#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include <glib.h>

#include "display-arrangement-geometry.h"

/* Neighbours share at least this part of the shorter edge, so the pointer has room to cross. */
enum {
    MINIMUM_SHARED_EDGE_DIVISOR = 3,
};

struct display_span {
    int start;
    int length;
};

struct snap_search {
    const struct display_rectangle *displays;
    size_t                          display_count;
    size_t                          dragged_index;
    int                             wished_x;
    int                             wished_y;
    int                             snap_distance;
    bool                            found;
    int64_t                         best_distance;
    struct display_rectangle        best_place;
};

static int
clamp_coordinate(
    int value,
    int minimum,
    int maximum
)
{
    if (value < minimum) {
        return minimum;
    }

    if (value > maximum) {
        return maximum;
    }

    return value;
}

static int
shared_edge_minimum(
    int first_length,
    int second_length
)
{
    int shorter_length = MIN(first_length, second_length);

    return MAX(1, shorter_length / MINIMUM_SHARED_EDGE_DIVISOR);
}

/* candidate when it is within snap_distance of start and nearer than best_start, which counts as snapped only when moved. */
static int
nearer_start(
    int start,
    int best_start,
    int candidate,
    int snap_distance
)
{
    int best_distance = best_start == start ? snap_distance + 1 : abs(best_start - start);

    if (abs(candidate - start) < best_distance) {
        return candidate;
    }

    return best_start;
}

/* The aligned start nearest to start, or start itself when none is within snap_distance. */
static int
align_start(
    int                 start,
    struct display_span anchor,
    int                 own_length,
    int                 snap_distance
)
{
    const int aligned_starts[] = {
        anchor.start,
        anchor.start + (anchor.length - own_length) / 2,
        anchor.start + anchor.length - own_length,
    };

    int best_start = start;

    for (size_t i = 0; i < G_N_ELEMENTS(aligned_starts); i++) {
        best_start = nearer_start(start, best_start, aligned_starts[i], snap_distance);
    }

    return best_start;
}

/* Along the shared edge: as wished, but keeping enough of the edge shared, then lined up. */
static int
slide_along_edge(
    struct display_span anchor,
    int                 own_length,
    int                 wished_start,
    int                 snap_distance
)
{
    int shared_minimum = shared_edge_minimum(anchor.length, own_length);
    int lowest_start   = anchor.start - own_length + shared_minimum;
    int highest_start  = anchor.start + anchor.length - shared_minimum;
    int start          = clamp_coordinate(wished_start, lowest_start, highest_start);

    return align_start(start, anchor, own_length, snap_distance);
}

static int
place_before_or_after(
    struct display_span anchor,
    int                 own_length,
    bool                after
)
{
    if (after) {
        return anchor.start + anchor.length;
    }

    return anchor.start - own_length;
}

static struct display_rectangle
place_left_or_right_of(
    const struct display_rectangle *anchor,
    const struct snap_search       *search,
    bool                            right
)
{
    struct display_rectangle place  = search->displays[search->dragged_index];
    struct display_span      across = {anchor->x, anchor->width};
    struct display_span      along  = {anchor->y, anchor->height};

    place.x = place_before_or_after(across, place.width, right);
    place.y = slide_along_edge(along, place.height, search->wished_y, search->snap_distance);

    return place;
}

static struct display_rectangle
place_above_or_below(
    const struct display_rectangle *anchor,
    const struct snap_search       *search,
    bool                            below
)
{
    struct display_rectangle place  = search->displays[search->dragged_index];
    struct display_span      across = {anchor->y, anchor->height};
    struct display_span      along  = {anchor->x, anchor->width};

    place.y = place_before_or_after(across, place.height, below);
    place.x = slide_along_edge(along, place.width, search->wished_x, search->snap_distance);

    return place;
}

static bool
spans_overlap(
    int first_start,
    int first_length,
    int second_start,
    int second_length
)
{
    if (first_start >= second_start + second_length) {
        return false;
    }

    return second_start < first_start + first_length;
}

static bool
rectangles_overlap(
    const struct display_rectangle *first,
    const struct display_rectangle *second
)
{
    if (!spans_overlap(first->x, first->width, second->x, second->width)) {
        return false;
    }

    return spans_overlap(first->y, first->height, second->y, second->height);
}

static bool
overlaps_other_display(
    const struct snap_search       *search,
    const struct display_rectangle *place,
    size_t                          index
)
{
    if (index == search->dragged_index) {
        return false;
    }

    return rectangles_overlap(place, &search->displays[index]);
}

static bool
overlaps_another_display(
    const struct snap_search       *search,
    const struct display_rectangle *place
)
{
    for (size_t i = 0; i < search->display_count; i++) {
        if (overlaps_other_display(search, place, i)) {
            return true;
        }
    }

    return false;
}

static int64_t
squared_distance_to_wish(
    const struct snap_search       *search,
    const struct display_rectangle *place
)
{
    int64_t horizontal = (int64_t)place->x - search->wished_x;
    int64_t vertical   = (int64_t)place->y - search->wished_y;

    return horizontal * horizontal + vertical * vertical;
}

static bool
is_better_place(
    const struct snap_search       *search,
    const struct display_rectangle *place
)
{
    if (overlaps_another_display(search, place)) {
        return false;
    }

    if (!search->found) {
        return true;
    }

    return squared_distance_to_wish(search, place) < search->best_distance;
}

static void
consider_place(
    struct snap_search             *search,
    const struct display_rectangle *place
)
{
    if (!is_better_place(search, place)) {
        return;
    }

    search->found         = true;
    search->best_distance = squared_distance_to_wish(search, place);
    search->best_place    = *place;
}

static void
consider_places_around(
    struct snap_search             *search,
    const struct display_rectangle *anchor
)
{
    struct display_rectangle places[] = {
        place_left_or_right_of(anchor, search, false),
        place_left_or_right_of(anchor, search, true),
        place_above_or_below(anchor, search, false),
        place_above_or_below(anchor, search, true),
    };

    for (size_t i = 0; i < G_N_ELEMENTS(places); i++) {
        consider_place(search, &places[i]);
    }
}

static void
search_every_neighbour(
    struct snap_search *search
)
{
    for (size_t i = 0; i < search->display_count; i++) {
        if (i != search->dragged_index) {
            consider_places_around(search, &search->displays[i]);
        }
    }
}

void
display_arrangement_snap_dragged_display(
    const struct display_rectangle *displays,
    size_t                          display_count,
    size_t                          dragged_index,
    int                             wished_x,
    int                             wished_y,
    int                             snap_distance,
    int                            *snapped_x,
    int                            *snapped_y
)
{
    struct snap_search search = {
        .displays      = displays,
        .display_count = display_count,
        .dragged_index = dragged_index,
        .wished_x      = wished_x,
        .wished_y      = wished_y,
        .snap_distance = snap_distance,
        .best_place    = displays[dragged_index],
    };

    search_every_neighbour(&search);

    *snapped_x = search.best_place.x;
    *snapped_y = search.best_place.y;
}

struct ordered_display {
    struct display_rectangle rectangle;
    size_t                   original_index;
};

static int
compare_left_to_right(
    const void *first_element,
    const void *second_element
)
{
    const struct ordered_display *first  = first_element;
    const struct ordered_display *second = second_element;

    if (first->rectangle.x != second->rectangle.x) {
        return first->rectangle.x < second->rectangle.x ? -1 : 1;
    }

    if (first->rectangle.y != second->rectangle.y) {
        return first->rectangle.y < second->rectangle.y ? -1 : 1;
    }

    return first->original_index < second->original_index ? -1 : 1;
}

static struct ordered_display *
order_left_to_right(
    const struct display_rectangle *displays,
    size_t                          display_count
)
{
    struct ordered_display *ordered = g_new0(struct ordered_display, display_count + 1);

    for (size_t i = 0; i < display_count; i++) {
        ordered[i].rectangle      = displays[i];
        ordered[i].original_index = i;
    }

    qsort(ordered, display_count, sizeof(*ordered), compare_left_to_right);

    return ordered;
}

/* Returns where the next monitor starts. */
static int
place_at_top_edge(
    struct display_rectangle *display,
    int                       x
)
{
    display->x = x;
    display->y = 0;

    return x + display->width;
}

void
display_arrangement_place_side_by_side(
    struct display_rectangle *displays,
    size_t                    display_count
)
{
    g_autofree struct ordered_display *ordered = order_left_to_right(displays, display_count);

    int next_x = 0;

    for (size_t i = 0; i < display_count; i++) {
        next_x = place_at_top_edge(&displays[ordered[i].original_index], next_x);
    }
}

static void
shift_displays(
    struct display_rectangle *displays,
    size_t                    display_count,
    int                       horizontal_shift,
    int                       vertical_shift
)
{
    for (size_t i = 0; i < display_count; i++) {
        displays[i].x += horizontal_shift;
        displays[i].y += vertical_shift;
    }
}

void
display_arrangement_move_to_origin(
    struct display_rectangle *displays,
    size_t                    display_count
)
{
    int left_edge = INT32_MAX;
    int top_edge  = INT32_MAX;

    for (size_t i = 0; i < display_count; i++) {
        left_edge = MIN(left_edge, displays[i].x);
        top_edge  = MIN(top_edge, displays[i].y);
    }

    shift_displays(displays, display_count, -left_edge, -top_edge);
}
