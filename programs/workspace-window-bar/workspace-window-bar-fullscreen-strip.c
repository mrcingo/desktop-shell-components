#include "workspace-window-bar-fullscreen-strip.h"
#include "layer-shell-window.h"

struct workspace_window_bar_fullscreen_strip {
    GtkWindow *window;
    GtkLabel  *label;
    char      *shown_label; // NULL while hidden
};

/* An empty input region lets every click reach the fullscreen window below. */
static void
pass_clicks_through(
    GtkWidget *strip_window,
    void      *unused_user_data
)
{
    cairo_region_t *no_region = cairo_region_create();

    gdk_surface_set_input_region(gtk_native_get_surface(GTK_NATIVE(strip_window)), no_region);
    cairo_region_destroy(no_region);
}

/* The overlay layer is the only one above fullscreen windows; ignoring the bars' space puts the strip at the very top. */
static GtkWindow *
create_strip_window(
    GtkApplication *application,
    GdkMonitor     *monitor
)
{
    const struct layer_shell_window_options window_options = {
        .surface_namespace = "workspace-window-bar-fullscreen-strip",
        .layer             = GTK_LAYER_SHELL_LAYER_OVERLAY,
        .monitor           = monitor,
        .anchored_edges    = LAYER_SHELL_WINDOW_EDGE_TOP | LAYER_SHELL_WINDOW_EDGE_LEFT | LAYER_SHELL_WINDOW_EDGE_RIGHT,
        .space_reservation = LAYER_SHELL_WINDOW_IGNORE_OTHER_RESERVATIONS,
        .keyboard_mode     = GTK_LAYER_SHELL_KEYBOARD_MODE_NONE,
    };

    GtkWindow *window = layer_shell_window_create(application, &window_options);

    gtk_widget_add_css_class(GTK_WIDGET(window), "workspace-window-bar-fullscreen-strip");
    gtk_window_set_default_size(window, 1, 1); // as tall as the label, not GTK's 200px
    g_signal_connect(window, "realize", G_CALLBACK(pass_clicks_through), NULL);

    return window;
}

static GtkLabel *
create_strip_label(void)
{
    GtkLabel *label = GTK_LABEL(gtk_label_new(NULL));

    gtk_label_set_ellipsize(label, PANGO_ELLIPSIZE_END);
    gtk_label_set_xalign(label, 0);
    gtk_widget_add_css_class(GTK_WIDGET(label), "workspace-window-bar-fullscreen-label");

    return label;
}

struct workspace_window_bar_fullscreen_strip *
workspace_window_bar_fullscreen_strip_create(
    GtkApplication *application,
    GdkMonitor     *monitor
)
{
    struct workspace_window_bar_fullscreen_strip *strip = g_new0(struct workspace_window_bar_fullscreen_strip, 1);

    strip->window = create_strip_window(application, monitor);
    strip->label  = create_strip_label();

    gtk_window_set_child(strip->window, GTK_WIDGET(strip->label));

    return strip;
}

void
workspace_window_bar_fullscreen_strip_destroy(
    struct workspace_window_bar_fullscreen_strip *strip
)
{
    if (strip == NULL) {
        return;
    }

    gtk_window_destroy(strip->window);
    g_free(strip->shown_label);
    g_free(strip);
}

static void
hide_strip(
    struct workspace_window_bar_fullscreen_strip *strip
)
{
    g_clear_pointer(&strip->shown_label, g_free);
    gtk_widget_set_visible(GTK_WIDGET(strip->window), false);
}

void
workspace_window_bar_fullscreen_strip_show_label(
    struct workspace_window_bar_fullscreen_strip *strip,
    const char                                   *label
)
{
    if (g_strcmp0(label, strip->shown_label) == 0) {
        return; // most tree updates change nothing here
    }

    if (label == NULL) {
        hide_strip(strip);
        return;
    }

    g_free(strip->shown_label);

    strip->shown_label = g_strdup(label);

    gtk_label_set_text(strip->label, label);
    gtk_window_present(strip->window);
}
