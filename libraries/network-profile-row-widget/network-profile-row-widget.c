#include "network-profile-row-widget.h"
#include "widget-box-assembly.h"

struct network_profile_row {
    struct network_connection_profile *profile;
    GtkWidget                         *list_row; // a reference is held, so the row outlives its list
    GtkWidget                         *icon;
    GtkWidget                         *name_label;
    GtkWidget                         *status_label;
    GtkWidget                         *message_label;
    bool                               is_waiting;
    guint                              position;
};

static const char *const activity_descriptions[] = {
    [NETWORK_PROFILE_INACTIVE]     = "Not connected",
    [NETWORK_PROFILE_ACTIVATING]   = "Connecting...",
    [NETWORK_PROFILE_ACTIVE]       = "Connected",
    [NETWORK_PROFILE_DEACTIVATING] = "Disconnecting...",
};

static const char *const kind_icon_names[] = {
    [NETWORK_PROFILE_KIND_OTHER]                   = "network-wired-symbolic",
    [NETWORK_PROFILE_KIND_WIRELESS]                = "network-wireless-symbolic",
    [NETWORK_PROFILE_KIND_WIRED]                   = "network-wired-symbolic",
    [NETWORK_PROFILE_KIND_VIRTUAL_PRIVATE_NETWORK] = "network-vpn-symbolic",
};

static void
set_label_text(
    GtkWidget  *label,
    const char *text
)
{
    if (g_strcmp0(gtk_label_get_text(GTK_LABEL(label)), text) != 0) {
        gtk_label_set_text(GTK_LABEL(label), text);
    }
}

static GtkWidget *
create_label(
    const char *css_class
)
{
    GtkWidget *label = gtk_label_new(NULL);

    gtk_label_set_xalign(GTK_LABEL(label), 0);
    gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
    gtk_widget_add_css_class(label, css_class);

    return label;
}

static const char *
describe_state(
    const struct network_profile_row *row
)
{
    if (row->is_waiting) {
        return "Please wait...";
    }

    return activity_descriptions[row->profile->activity];
}

static void
refresh_row(
    struct network_profile_row *row
)
{
    gtk_image_set_from_icon_name(GTK_IMAGE(row->icon), kind_icon_names[row->profile->kind]);
    set_label_text(row->name_label, row->profile->name);
    set_label_text(row->status_label, describe_state(row));
}

static GtkWidget *
create_texts(
    struct network_profile_row *row
)
{
    GtkWidget *const lines[] = {row->name_label, row->status_label, row->message_label};
    GtkWidget       *texts   = widget_box_assemble(GTK_ORIENTATION_VERTICAL, 0, lines, G_N_ELEMENTS(lines));

    gtk_widget_set_hexpand(texts, TRUE);

    return texts;
}

static void
create_widgets(
    struct network_profile_row *row
)
{
    row->icon          = gtk_image_new();
    row->name_label    = create_label("network-profile-name");
    row->status_label  = create_label("network-chooser-secondary-text");
    row->message_label = create_label("network-chooser-message");

    gtk_label_set_wrap(GTK_LABEL(row->message_label), TRUE);
    gtk_widget_set_visible(row->message_label, FALSE);
}

static GtkWidget *
create_list_row(
    struct network_profile_row *row
)
{
    GtkWidget *list_row = g_object_ref_sink(gtk_list_box_row_new());

    create_widgets(row);

    GtkWidget *const parts[] = {row->icon, create_texts(row)};

    gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(list_row), widget_box_assemble(GTK_ORIENTATION_HORIZONTAL, 8, parts, 2));
    gtk_widget_add_css_class(list_row, "network-profile-row");

    return list_row;
}

struct network_profile_row *
network_profile_row_create(
    const struct network_connection_profile *profile
)
{
    struct network_profile_row *row = g_new0(struct network_profile_row, 1);

    row->profile  = network_connection_profile_copy(profile);
    row->list_row = create_list_row(row);

    refresh_row(row);

    return row;
}

void
network_profile_row_destroy(
    struct network_profile_row *row
)
{
    if (row == NULL) {
        return;
    }

    g_object_unref(row->list_row);
    network_connection_profile_free(row->profile);
    g_free(row);
}

GtkWidget *
network_profile_row_get_widget(
    struct network_profile_row *row
)
{
    return row->list_row;
}

const struct network_connection_profile *
network_profile_row_get_profile(
    const struct network_profile_row *row
)
{
    return row->profile;
}

/* A new state ends the wait. */
void
network_profile_row_update(
    struct network_profile_row              *row,
    const struct network_connection_profile *profile
)
{
    row->is_waiting = row->is_waiting && profile->activity == row->profile->activity;

    network_connection_profile_free(row->profile);

    row->profile = network_connection_profile_copy(profile);

    refresh_row(row);
}

void
network_profile_row_set_waiting(
    struct network_profile_row *row,
    bool                        is_waiting
)
{
    row->is_waiting = is_waiting;

    refresh_row(row);
}

void
network_profile_row_show_message(
    struct network_profile_row *row,
    const char                 *message
)
{
    set_label_text(row->message_label, message);
    gtk_widget_set_visible(row->message_label, message[0] != '\0');
}

void
network_profile_row_set_position(
    struct network_profile_row *row,
    guint                       position
)
{
    row->position = position;
}

guint
network_profile_row_get_position(
    const struct network_profile_row *row
)
{
    return row->position;
}
