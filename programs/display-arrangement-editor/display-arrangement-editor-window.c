#include "display-arrangement-editor-window.h"
#include "display-arrangement-canvas.h"

static const char window_title[] = "Display arrangement";

static const char unlocked_hint[] = "Drag a screen to where it stands on your desk. Lock to keep this arrangement "
                                    "whenever these screens are connected.";

static const char locked_hint[] = "Locked: this arrangement comes back whenever these screens are connected.";

static const char single_screen_hint[] = "Only one screen is connected.";

static const char *window_css_classes[] = {"desktop-shell-component", "display-arrangement-editor", NULL};

enum {
    DEFAULT_WINDOW_WIDTH  = 720,
    DEFAULT_WINDOW_HEIGHT = 460,
};

struct display_arrangement_editor_window {
    const struct display_arrangement_editor_window_handler *handler;
    void                                                   *user_data;
    struct display_arrangement_canvas                      *canvas;

    GtkWidget *window;
    GtkWidget *hint_label;
    GtkWidget *side_by_side_button;
    GtkWidget *lock_button;

    bool   is_locked;
    size_t output_count;
};

static void
handle_arrangement_changed(
    void                                *user_data,
    const struct compositor_output_list *arrangement
)
{
    struct display_arrangement_editor_window *window = user_data;

    window->handler->handle_arrangement_changed(window->user_data, arrangement);
}

static const struct display_arrangement_canvas_handler canvas_handler = {
    .handle_arrangement_changed = handle_arrangement_changed,
};

static void
handle_side_by_side_clicked(
    GtkButton *button,
    gpointer   user_data
)
{
    struct display_arrangement_editor_window *window = user_data;

    window->handler->handle_side_by_side_requested(window->user_data);
}

static void
handle_lock_clicked(
    GtkButton *button,
    gpointer   user_data
)
{
    struct display_arrangement_editor_window *window = user_data;

    window->handler->handle_lock_requested(window->user_data, !window->is_locked);
}

static const char *
choose_hint(
    const struct display_arrangement_editor_window *window
)
{
    if (window->is_locked) {
        return locked_hint;
    }

    if (window->output_count < 2) {
        return single_screen_hint;
    }

    return unlocked_hint;
}

static bool
can_arrange_side_by_side(
    const struct display_arrangement_editor_window *window
)
{
    if (window->is_locked) {
        return false;
    }

    return window->output_count > 1;
}

static void
update_controls(
    struct display_arrangement_editor_window *window
)
{
    gtk_label_set_text(GTK_LABEL(window->hint_label), choose_hint(window));
    gtk_widget_remove_css_class(window->hint_label, "error");
    gtk_button_set_label(GTK_BUTTON(window->lock_button), window->is_locked ? "Unlock" : "Lock arrangement");
    gtk_widget_set_sensitive(window->side_by_side_button, can_arrange_side_by_side(window));
}

static GtkWidget *
create_button(
    const char *label,
    GCallback   click_handler,
    void       *user_data
)
{
    GtkWidget *button = gtk_button_new_with_label(label);

    g_signal_connect(button, "clicked", click_handler, user_data);

    return button;
}

static void
push_to_end_of_row(
    GtkWidget *widget
)
{
    gtk_widget_set_hexpand(widget, TRUE);
    gtk_widget_set_halign(widget, GTK_ALIGN_END);
}

static GtkWidget *
build_button_row(
    struct display_arrangement_editor_window *window
)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    window->side_by_side_button = create_button("Side by side", G_CALLBACK(handle_side_by_side_clicked), window);
    window->lock_button         = create_button("Lock arrangement", G_CALLBACK(handle_lock_clicked), window);

    push_to_end_of_row(window->lock_button);
    gtk_box_append(GTK_BOX(row), window->side_by_side_button);
    gtk_box_append(GTK_BOX(row), window->lock_button);

    return row;
}

static GtkWidget *
build_hint_label(void)
{
    GtkWidget *label = gtk_label_new(NULL);

    gtk_label_set_wrap(GTK_LABEL(label), TRUE);
    gtk_label_set_xalign(GTK_LABEL(label), 0);
    gtk_widget_add_css_class(label, "display-arrangement-editor-hint");

    return label;
}

static GtkWidget *
build_content(
    struct display_arrangement_editor_window *window
)
{
    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);

    window->hint_label = build_hint_label();

    gtk_widget_add_css_class(content, "display-arrangement-editor-content");
    gtk_box_append(GTK_BOX(content), display_arrangement_canvas_get_root_widget(window->canvas));
    gtk_box_append(GTK_BOX(content), window->hint_label);
    gtk_box_append(GTK_BOX(content), build_button_row(window));

    return content;
}

/* Escape closes the window, as in the settings dialogs people know. */
static void
add_escape_to_close(
    GtkWidget *window
)
{
    GtkEventController *shortcuts = gtk_shortcut_controller_new();
    GtkShortcut *shortcut = gtk_shortcut_new(gtk_keyval_trigger_new(GDK_KEY_Escape, 0), gtk_named_action_new("window.close"));

    gtk_shortcut_controller_add_shortcut(GTK_SHORTCUT_CONTROLLER(shortcuts), shortcut);
    gtk_widget_add_controller(window, shortcuts);
}

static void
build_window(
    struct display_arrangement_editor_window *window,
    GtkApplication                           *gtk_application
)
{
    window->window = gtk_application_window_new(gtk_application);

    g_object_add_weak_pointer(G_OBJECT(window->window), (gpointer *)&window->window);
    gtk_window_set_title(GTK_WINDOW(window->window), window_title);
    gtk_window_set_default_size(GTK_WINDOW(window->window), DEFAULT_WINDOW_WIDTH, DEFAULT_WINDOW_HEIGHT);
    gtk_widget_set_css_classes(window->window, window_css_classes);
    gtk_window_set_child(GTK_WINDOW(window->window), build_content(window));
    add_escape_to_close(window->window);
}

struct display_arrangement_editor_window *
display_arrangement_editor_window_create(
    GtkApplication                                         *gtk_application,
    int                                                     snap_distance,
    const struct display_arrangement_editor_window_handler *handler,
    void                                                   *user_data
)
{
    struct display_arrangement_editor_window *window = g_new0(struct display_arrangement_editor_window, 1);

    *window = (struct display_arrangement_editor_window){.handler = handler, .user_data = user_data};

    window->canvas = display_arrangement_canvas_create(snap_distance, &canvas_handler, window);

    build_window(window, gtk_application);
    update_controls(window);
    gtk_window_present(GTK_WINDOW(window->window));

    return window;
}

/* People may have closed the window already; its weak pointer then reads NULL. */
static void
close_window_if_open(
    struct display_arrangement_editor_window *window
)
{
    if (window->window == NULL) {
        return;
    }

    g_object_remove_weak_pointer(G_OBJECT(window->window), (gpointer *)&window->window);
    gtk_window_destroy(GTK_WINDOW(window->window));
}

void
display_arrangement_editor_window_destroy(
    struct display_arrangement_editor_window *window
)
{
    if (window == NULL) {
        return;
    }

    close_window_if_open(window);
    display_arrangement_canvas_destroy(window->canvas);
    g_free(window);
}

void
display_arrangement_editor_window_show_outputs(
    struct display_arrangement_editor_window *window,
    const struct compositor_output_list      *outputs
)
{
    window->output_count = outputs->count;

    display_arrangement_canvas_show_outputs(window->canvas, outputs);
    update_controls(window);
}

void
display_arrangement_editor_window_show_locked(
    struct display_arrangement_editor_window *window,
    bool                                      is_locked
)
{
    window->is_locked = is_locked;

    display_arrangement_canvas_set_locked(window->canvas, is_locked);
    update_controls(window);
}

void
display_arrangement_editor_window_show_problem(
    struct display_arrangement_editor_window *window,
    const char                               *message
)
{
    gtk_label_set_text(GTK_LABEL(window->hint_label), message);
    gtk_widget_add_css_class(window->hint_label, "error");
}
