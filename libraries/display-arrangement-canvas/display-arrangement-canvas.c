#include <limits.h>
#include <math.h>

#include "display-arrangement-canvas.h"
#include "display-arrangement-geometry.h"

/* The arrangement fills this share of the canvas, leaving room to drag a monitor to any side. */
static const double filled_share_of_canvas = 0.6;

/* Pixels between boxes that touch, so neighbours read as separate monitors. */
enum {
    SCREEN_BOX_GAP = 4,
};

struct display_arrangement_canvas {
    GtkWidget                                       *root_widget; // an overlay: the size probe below, the boxes above
    GtkWidget                                       *size_probe;
    GtkWidget                                       *screen_area;
    GtkGesture                                      *drag_gesture; // owned by screen_area
    const struct display_arrangement_canvas_handler *handler;
    void                                            *user_data;
    int                                              snap_distance;
    bool                                             is_locked;

    struct compositor_output_list *outputs;
    struct display_rectangle      *rectangles; // outputs' places, moved while dragging
    GPtrArray                     *screen_boxes;

    int    canvas_width;
    int    canvas_height;
    double scale; // canvas pixels per layout unit
    double offset_x;
    double offset_y;

    int                      dragged_index; // -1 when nothing is dragged
    struct display_rectangle drag_start;
};

struct layout_bounds {
    int left;
    int top;
    int right;
    int bottom;
};

static void
include_rectangle(
    struct layout_bounds           *bounds,
    const struct display_rectangle *rectangle
)
{
    bounds->left   = MIN(bounds->left, rectangle->x);
    bounds->top    = MIN(bounds->top, rectangle->y);
    bounds->right  = MAX(bounds->right, rectangle->x + rectangle->width);
    bounds->bottom = MAX(bounds->bottom, rectangle->y + rectangle->height);
}

static struct layout_bounds
measure_layout_bounds(
    const struct display_arrangement_canvas *canvas
)
{
    struct layout_bounds bounds = {INT_MAX, INT_MAX, INT_MIN, INT_MIN};

    for (size_t i = 0; i < canvas->outputs->count; i++) {
        include_rectangle(&bounds, &canvas->rectangles[i]);
    }

    return bounds;
}

/* Scale and offset that center the arrangement; kept during a drag so the boxes do not jump. */
static void
fit_layout_to_canvas(
    struct display_arrangement_canvas *canvas
)
{
    struct layout_bounds bounds        = measure_layout_bounds(canvas);
    double               layout_width  = MAX(1, bounds.right - bounds.left);
    double               layout_height = MAX(1, bounds.bottom - bounds.top);

    canvas->scale    = filled_share_of_canvas * MIN(canvas->canvas_width / layout_width, canvas->canvas_height / layout_height);
    canvas->offset_x = (canvas->canvas_width - layout_width * canvas->scale) / 2 - bounds.left * canvas->scale;
    canvas->offset_y = (canvas->canvas_height - layout_height * canvas->scale) / 2 - bounds.top * canvas->scale;
}

static void
place_screen_box(
    struct display_arrangement_canvas *canvas,
    size_t                             index
)
{
    const struct display_rectangle *rectangle = &canvas->rectangles[index];
    GtkWidget                      *box       = g_ptr_array_index(canvas->screen_boxes, index);
    int                             width     = MAX(1, (int)lround(rectangle->width * canvas->scale) - SCREEN_BOX_GAP);
    int                             height    = MAX(1, (int)lround(rectangle->height * canvas->scale) - SCREEN_BOX_GAP);

    gtk_widget_set_size_request(box, width, height);
    gtk_fixed_move(
        GTK_FIXED(canvas->screen_area),
        box,
        canvas->offset_x + rectangle->x * canvas->scale + SCREEN_BOX_GAP / 2.0,
        canvas->offset_y + rectangle->y * canvas->scale + SCREEN_BOX_GAP / 2.0
    );
}

static void
place_every_screen_box(
    struct display_arrangement_canvas *canvas
)
{
    if (canvas->outputs->count == 0) {
        return;
    }

    fit_layout_to_canvas(canvas);

    for (size_t i = 0; i < canvas->outputs->count; i++) {
        place_screen_box(canvas, i);
    }
}

static GtkWidget *
create_screen_label(
    const char *text,
    const char *css_class
)
{
    GtkWidget *label = gtk_label_new(text);

    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
    gtk_widget_add_css_class(label, css_class);

    return label;
}

/* "1920 x 1080 on HDMI-A-1"; the connector is left out when it already names the monitor. */
static char *
describe_screen(
    const struct compositor_listed_output *output
)
{
    if (g_strcmp0(output->display_name, output->connector_name) == 0) {
        return g_strdup_printf("%d x %d", output->mode_width, output->mode_height);
    }

    return g_strdup_printf("%d x %d on %s", output->mode_width, output->mode_height, output->connector_name);
}

/* The labels sit in the middle of the box whatever its size. */
static GtkWidget *
create_centered_labels(
    const struct compositor_listed_output *output
)
{
    GtkWidget *labels = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);

    g_autofree char *details = describe_screen(output);

    gtk_widget_set_valign(labels, GTK_ALIGN_CENTER);
    gtk_widget_set_vexpand(labels, TRUE);
    gtk_box_append(GTK_BOX(labels), create_screen_label(output->display_name, "display-arrangement-screen-name"));
    gtk_box_append(GTK_BOX(labels), create_screen_label(details, "display-arrangement-screen-details"));

    return labels;
}

static GtkWidget *
create_screen_box(
    const struct compositor_listed_output *output
)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    gtk_widget_add_css_class(box, "display-arrangement-screen");
    gtk_widget_set_overflow(box, GTK_OVERFLOW_HIDDEN);
    gtk_box_append(GTK_BOX(box), create_centered_labels(output));

    return box;
}

static void
remove_screen_boxes(
    struct display_arrangement_canvas *canvas
)
{
    for (guint i = 0; i < canvas->screen_boxes->len; i++) {
        gtk_fixed_remove(GTK_FIXED(canvas->screen_area), g_ptr_array_index(canvas->screen_boxes, i));
    }

    g_ptr_array_set_size(canvas->screen_boxes, 0);
}

static void
add_screen_boxes(
    struct display_arrangement_canvas *canvas
)
{
    for (size_t i = 0; i < canvas->outputs->count; i++) {
        GtkWidget *box = create_screen_box(&canvas->outputs->outputs[i]);

        gtk_fixed_put(GTK_FIXED(canvas->screen_area), box, 0, 0);
        g_ptr_array_add(canvas->screen_boxes, box);
    }
}

static void
copy_rectangles_from_outputs(
    struct display_arrangement_canvas *canvas
)
{
    g_free(canvas->rectangles);

    canvas->rectangles = g_new0(struct display_rectangle, canvas->outputs->count + 1);

    for (size_t i = 0; i < canvas->outputs->count; i++) {
        const struct compositor_listed_output *output = &canvas->outputs->outputs[i];

        canvas->rectangles[i] = (struct display_rectangle){output->x, output->y, output->width, output->height};
    }
}

static void
handle_canvas_resized(
    GtkDrawingArea *size_probe,
    int             width,
    int             height,
    gpointer        user_data
)
{
    struct display_arrangement_canvas *canvas = user_data;

    canvas->canvas_width  = width;
    canvas->canvas_height = height;

    place_every_screen_box(canvas);
}

static bool
is_within_span(
    double coordinate,
    int    start,
    int    length
)
{
    if (coordinate < start) {
        return false;
    }

    return coordinate < start + length;
}

static bool
contains_canvas_point(
    const struct display_arrangement_canvas *canvas,
    const struct display_rectangle          *rectangle,
    double                                   canvas_x,
    double                                   canvas_y
)
{
    double layout_x = (canvas_x - canvas->offset_x) / canvas->scale;
    double layout_y = (canvas_y - canvas->offset_y) / canvas->scale;

    if (!is_within_span(layout_x, rectangle->x, rectangle->width)) {
        return false;
    }

    return is_within_span(layout_y, rectangle->y, rectangle->height);
}

static int
find_screen_at(
    const struct display_arrangement_canvas *canvas,
    double                                   canvas_x,
    double                                   canvas_y
)
{
    for (size_t i = 0; i < canvas->outputs->count; i++) {
        if (contains_canvas_point(canvas, &canvas->rectangles[i], canvas_x, canvas_y)) {
            return (int)i;
        }
    }

    return -1;
}

static GtkWidget *
dragged_screen_box(
    const struct display_arrangement_canvas *canvas
)
{
    return g_ptr_array_index(canvas->screen_boxes, canvas->dragged_index);
}

/* Before the first size is known there is no scale to drag with. */
static bool
can_drag(
    const struct display_arrangement_canvas *canvas
)
{
    if (canvas->is_locked) {
        return false;
    }

    return canvas->scale > 0;
}

static void
handle_drag_begin(
    GtkGestureDrag *gesture,
    double          start_x,
    double          start_y,
    gpointer        user_data
)
{
    struct display_arrangement_canvas *canvas = user_data;

    canvas->dragged_index = can_drag(canvas) ? find_screen_at(canvas, start_x, start_y) : -1;

    if (canvas->dragged_index < 0) {
        gtk_gesture_set_state(GTK_GESTURE(gesture), GTK_EVENT_SEQUENCE_DENIED);
        return;
    }

    canvas->drag_start = canvas->rectangles[canvas->dragged_index];

    gtk_widget_add_css_class(dragged_screen_box(canvas), "dragged");
}

static void
handle_drag_update(
    GtkGestureDrag *gesture,
    double          offset_x,
    double          offset_y,
    gpointer        user_data
)
{
    struct display_arrangement_canvas *canvas    = user_data;
    struct display_rectangle          *rectangle = NULL;

    if (canvas->dragged_index < 0) {
        return;
    }

    rectangle = &canvas->rectangles[canvas->dragged_index];

    display_arrangement_snap_dragged_display(
        canvas->rectangles,
        canvas->outputs->count,
        (size_t)canvas->dragged_index,
        canvas->drag_start.x + (int)lround(offset_x / canvas->scale),
        canvas->drag_start.y + (int)lround(offset_y / canvas->scale),
        (int)lround(canvas->snap_distance / canvas->scale),
        &rectangle->x,
        &rectangle->y
    );
    place_screen_box(canvas, (size_t)canvas->dragged_index);
}

static struct compositor_output_list *
build_dropped_arrangement(
    const struct display_arrangement_canvas *canvas
)
{
    struct compositor_output_list *arrangement = compositor_output_list_copy(canvas->outputs);

    for (size_t i = 0; i < arrangement->count; i++) {
        arrangement->outputs[i].x = canvas->rectangles[i].x;
        arrangement->outputs[i].y = canvas->rectangles[i].y;
    }

    return arrangement;
}

static bool
was_moved(
    const struct display_arrangement_canvas *canvas
)
{
    const struct display_rectangle *rectangle = &canvas->rectangles[canvas->dragged_index];

    if (rectangle->x != canvas->drag_start.x) {
        return true;
    }

    return rectangle->y != canvas->drag_start.y;
}

static void
report_dropped_arrangement(
    struct display_arrangement_canvas *canvas
)
{
    display_arrangement_move_to_origin(canvas->rectangles, canvas->outputs->count);

    struct compositor_output_list *arrangement = build_dropped_arrangement(canvas);

    canvas->handler->handle_arrangement_changed(canvas->user_data, arrangement);
    compositor_output_list_destroy(arrangement);
}

static void
finish_drag(
    struct display_arrangement_canvas *canvas
)
{
    gtk_widget_remove_css_class(dragged_screen_box(canvas), "dragged");

    if (was_moved(canvas)) {
        report_dropped_arrangement(canvas);
    }
}

static void
handle_drag_end(
    GtkGestureDrag *gesture,
    double          offset_x,
    double          offset_y,
    gpointer        user_data
)
{
    struct display_arrangement_canvas *canvas = user_data;

    if (canvas->dragged_index < 0) {
        return;
    }

    finish_drag(canvas);

    canvas->dragged_index = -1;

    place_every_screen_box(canvas);
}

static void
connect_drag_gesture(
    struct display_arrangement_canvas *canvas
)
{
    canvas->drag_gesture = gtk_gesture_drag_new();

    g_signal_connect(canvas->drag_gesture, "drag-begin", G_CALLBACK(handle_drag_begin), canvas);
    g_signal_connect(canvas->drag_gesture, "drag-update", G_CALLBACK(handle_drag_update), canvas);
    g_signal_connect(canvas->drag_gesture, "drag-end", G_CALLBACK(handle_drag_end), canvas);
    gtk_widget_add_controller(canvas->screen_area, GTK_EVENT_CONTROLLER(canvas->drag_gesture));
}

/* Forgets the drag before resetting the gesture, whose drag-end must not report a drop. */
static void
cancel_drag(
    struct display_arrangement_canvas *canvas
)
{
    if (canvas->dragged_index >= 0) {
        gtk_widget_remove_css_class(dragged_screen_box(canvas), "dragged");
    }

    canvas->dragged_index = -1;

    gtk_event_controller_reset(GTK_EVENT_CONTROLLER(canvas->drag_gesture));
}

/* Fills the canvas and reports its size; the boxes lie above it. */
static GtkWidget *
create_size_probe(void)
{
    GtkWidget *size_probe = gtk_drawing_area_new();

    gtk_widget_set_hexpand(size_probe, TRUE);
    gtk_widget_set_vexpand(size_probe, TRUE);

    return size_probe;
}

static void
build_widgets(
    struct display_arrangement_canvas *canvas
)
{
    canvas->root_widget = g_object_ref_sink(gtk_overlay_new());
    canvas->size_probe  = create_size_probe();
    canvas->screen_area = gtk_fixed_new();

    gtk_widget_add_css_class(canvas->root_widget, "display-arrangement-canvas");
    gtk_overlay_set_child(GTK_OVERLAY(canvas->root_widget), canvas->size_probe);
    gtk_overlay_add_overlay(GTK_OVERLAY(canvas->root_widget), canvas->screen_area);
}

static struct display_arrangement_canvas *
allocate_canvas(
    int                                              snap_distance,
    const struct display_arrangement_canvas_handler *handler,
    void                                            *user_data
)
{
    struct display_arrangement_canvas *canvas = g_new0(struct display_arrangement_canvas, 1);

    *canvas = (struct display_arrangement_canvas){
        .handler       = handler,
        .user_data     = user_data,
        .snap_distance = snap_distance,
        .dragged_index = -1,
        .outputs       = g_new0(struct compositor_output_list, 1),
        .screen_boxes  = g_ptr_array_new(),
    };

    return canvas;
}

struct display_arrangement_canvas *
display_arrangement_canvas_create(
    int                                              snap_distance,
    const struct display_arrangement_canvas_handler *handler,
    void                                            *user_data
)
{
    struct display_arrangement_canvas *canvas = allocate_canvas(snap_distance, handler, user_data);

    build_widgets(canvas);
    connect_drag_gesture(canvas);
    g_signal_connect(canvas->size_probe, "resize", G_CALLBACK(handle_canvas_resized), canvas);

    return canvas;
}

static void
disconnect_signals(
    struct display_arrangement_canvas *canvas
)
{
    g_signal_handlers_disconnect_by_data(canvas->size_probe, canvas);
    g_signal_handlers_disconnect_by_data(canvas->drag_gesture, canvas);
}

static void
free_shown_outputs(
    struct display_arrangement_canvas *canvas
)
{
    g_ptr_array_unref(canvas->screen_boxes);
    compositor_output_list_destroy(canvas->outputs);
    g_free(canvas->rectangles);
}

void
display_arrangement_canvas_destroy(
    struct display_arrangement_canvas *canvas
)
{
    if (canvas == NULL) {
        return;
    }

    disconnect_signals(canvas);
    g_object_unref(canvas->root_widget);
    free_shown_outputs(canvas);
    g_free(canvas);
}

GtkWidget *
display_arrangement_canvas_get_root_widget(
    struct display_arrangement_canvas *canvas
)
{
    return canvas->root_widget;
}

void
display_arrangement_canvas_show_outputs(
    struct display_arrangement_canvas   *canvas,
    const struct compositor_output_list *outputs
)
{
    cancel_drag(canvas);
    remove_screen_boxes(canvas);
    compositor_output_list_destroy(canvas->outputs);

    canvas->outputs = compositor_output_list_copy(outputs);

    copy_rectangles_from_outputs(canvas);
    add_screen_boxes(canvas);
    place_every_screen_box(canvas);
}

void
display_arrangement_canvas_set_locked(
    struct display_arrangement_canvas *canvas,
    bool                               is_locked
)
{
    canvas->is_locked = is_locked;

    if (is_locked) {
        cancel_drag(canvas);
        gtk_widget_add_css_class(canvas->root_widget, "locked");

        return;
    }

    gtk_widget_remove_css_class(canvas->root_widget, "locked");
}
