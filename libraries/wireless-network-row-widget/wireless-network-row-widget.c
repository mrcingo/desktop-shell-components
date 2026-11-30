#include "wireless-network-row-widget.h"
#include "widget-box-assembly.h"
#include "wireless-password-rules.h"

struct wireless_network_row {
    struct wireless_network *network;
    GtkWidget               *list_row; // a reference is held, so the row outlives its list

    GtkWidget *signal_icon;
    GtkWidget *name_label;
    GtkWidget *status_label;
    GtkWidget *strength_label;
    GtkWidget *details; // shown while expanded
    GtkWidget *message_label;
    GtkWidget *password_entry;
    GtkWidget *automatic_check;
    GtkWidget *forget_button;
    GtkWidget *primary_button; // Connect, Disconnect or Settings

    bool  is_expanded;
    bool  is_waiting;
    bool  asks_for_password; // after a wrong or missing password
    bool  device_is_connecting;
    guint position;

    const struct wireless_network_row_handler *handler;
    void                                      *user_data;
};

enum primary_action {
    PRIMARY_ACTION_CONNECT,
    PRIMARY_ACTION_DISCONNECT,
    PRIMARY_ACTION_OPEN_SETTINGS,
};

static const char *const primary_action_labels[] = {
    [PRIMARY_ACTION_CONNECT]       = "Connect",
    [PRIMARY_ACTION_DISCONNECT]    = "Disconnect",
    [PRIMARY_ACTION_OPEN_SETTINGS] = "Settings",
};

static const char *const security_descriptions[] = {
    [WIRELESS_NETWORK_SECURITY_OPEN]          = "Open",
    [WIRELESS_NETWORK_SECURITY_ENHANCED_OPEN] = "Open, encrypted",
    [WIRELESS_NETWORK_SECURITY_PERSONAL]      = "Secured",
    [WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL] = "Secured",
    [WIRELESS_NETWORK_SECURITY_ENTERPRISE]    = "Secured, join in the settings",
    [WIRELESS_NETWORK_SECURITY_LEGACY]        = "Old security (WEP), join in the settings",
};

static const char *const connected_descriptions[] = {
    [WIRELESS_NETWORK_SECURITY_OPEN]          = "Connected, open",
    [WIRELESS_NETWORK_SECURITY_ENHANCED_OPEN] = "Connected, encrypted",
    [WIRELESS_NETWORK_SECURITY_PERSONAL]      = "Connected, secured",
    [WIRELESS_NETWORK_SECURITY_WPA3_PERSONAL] = "Connected, secured",
    [WIRELESS_NETWORK_SECURITY_ENTERPRISE]    = "Connected, secured",
    [WIRELESS_NETWORK_SECURITY_LEGACY]        = "Connected, old security (WEP)",
};

/* The weakest signal, in percent, each icon stands for; the first match wins. */
static const struct {
    unsigned    lowest_strength_percent;
    const char *icon_name;
} signal_icons[] = {
    {80, "network-wireless-signal-excellent-symbolic"},
    {55, "network-wireless-signal-good-symbolic"     },
    {30, "network-wireless-signal-ok-symbolic"       },
    {5,  "network-wireless-signal-weak-symbolic"     },
    {0,  "network-wireless-signal-none-symbolic"     },
};

/* ---- small helpers */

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
signal_icon_name(
    unsigned strength_percent
)
{
    for (size_t i = 0; i < G_N_ELEMENTS(signal_icons); i++) {
        if (strength_percent >= signal_icons[i].lowest_strength_percent) {
            return signal_icons[i].icon_name;
        }
    }

    return signal_icons[G_N_ELEMENTS(signal_icons) - 1].icon_name;
}

static bool
is_saved(
    const struct wireless_network_row *row
)
{
    return row->network->saved_profile_path != NULL;
}

/* A saved enterprise network was set up elsewhere and can be joined from here. */
static bool
can_join_here(
    const struct wireless_network_row *row
)
{
    if (is_saved(row)) {
        return true;
    }

    return wireless_network_security_is_supported(row->network->security);
}

static bool
is_connecting(
    const struct wireless_network_row *row
)
{
    if (row->is_waiting) {
        return true;
    }

    return row->network->is_active && row->device_is_connecting;
}

/* ---- what is shown */

static enum primary_action
choose_primary_action(
    const struct wireless_network_row *row
)
{
    if (row->network->is_active) {
        return PRIMARY_ACTION_DISCONNECT;
    }

    if (!can_join_here(row)) {
        return PRIMARY_ACTION_OPEN_SETTINGS;
    }

    return PRIMARY_ACTION_CONNECT;
}

static const char *
describe_state(
    const struct wireless_network_row *row
)
{
    if (is_connecting(row)) {
        return "Connecting...";
    }

    if (row->network->is_active) {
        return connected_descriptions[row->network->security];
    }

    return security_descriptions[row->network->security];
}

/* A new network with a password asks for it at once; a saved one only after its password failed. */
static bool
shows_password_field(
    const struct wireless_network_row *row
)
{
    if (choose_primary_action(row) != PRIMARY_ACTION_CONNECT) {
        return false;
    }

    if (row->asks_for_password) {
        return true;
    }

    return !is_saved(row) && wireless_network_security_asks_for_password(row->network->security);
}

static bool
shows_automatic_choice(
    const struct wireless_network_row *row
)
{
    if (is_saved(row)) {
        return false;
    }

    return choose_primary_action(row) == PRIMARY_ACTION_CONNECT;
}

static void
refresh_summary(
    struct wireless_network_row *row
)
{
    g_autofree char *strength_text = g_strdup_printf("%u%%", row->network->strength_percent);

    gtk_image_set_from_icon_name(GTK_IMAGE(row->signal_icon), signal_icon_name(row->network->strength_percent));
    set_label_text(row->name_label, row->network->display_name);
    set_label_text(row->status_label, describe_state(row));
    set_label_text(row->strength_label, strength_text);
}

static void
refresh_details(
    struct wireless_network_row *row
)
{
    gtk_widget_set_visible(row->details, row->is_expanded);
    gtk_widget_set_visible(row->password_entry, shows_password_field(row));
    gtk_widget_set_visible(row->automatic_check, shows_automatic_choice(row));
    gtk_widget_set_visible(row->forget_button, is_saved(row));
    gtk_button_set_label(GTK_BUTTON(row->primary_button), primary_action_labels[choose_primary_action(row)]);
    gtk_widget_set_sensitive(row->primary_button, !is_connecting(row));
}

static void
refresh_row(
    struct wireless_network_row *row
)
{
    refresh_summary(row);
    refresh_details(row);

    if (row->network->is_active) {
        gtk_widget_add_css_class(row->list_row, "active-network");
    } else {
        gtk_widget_remove_css_class(row->list_row, "active-network");
    }
}

/* ---- actions */

static bool
connects_automatically(
    const struct wireless_network_row *row
)
{
    return gtk_check_button_get_active(GTK_CHECK_BUTTON(row->automatic_check));
}

/* A password that cannot work is refused here, with the reason, before anything is sent. */
static void
connect_with_password(
    struct wireless_network_row *row
)
{
    const char                    *password = gtk_editable_get_text(GTK_EDITABLE(row->password_entry));
    enum wireless_password_problem problem  = wireless_password_check(row->network->security, password);

    if (problem != WIRELESS_PASSWORD_ACCEPTABLE) {
        wireless_network_row_show_message(row, wireless_password_problem_describe(problem));
        return;
    }

    row->handler->handle_connect(row->user_data, row->network, password, connects_automatically(row));
    gtk_editable_set_text(GTK_EDITABLE(row->password_entry), "");
}

static void
connect(
    struct wireless_network_row *row
)
{
    wireless_network_row_show_message(row, "");

    if (shows_password_field(row)) {
        connect_with_password(row);
        return;
    }

    row->handler->handle_connect(row->user_data, row->network, NULL, connects_automatically(row));
}

static void
disconnect(
    struct wireless_network_row *row
)
{
    row->handler->handle_disconnect(row->user_data, row->network);
}

static void
open_settings(
    struct wireless_network_row *row
)
{
    row->handler->handle_open_settings(row->user_data);
}

static void (*const primary_actions[])(struct wireless_network_row *row) = {
    [PRIMARY_ACTION_CONNECT]       = connect,
    [PRIMARY_ACTION_DISCONNECT]    = disconnect,
    [PRIMARY_ACTION_OPEN_SETTINGS] = open_settings,
};

static void
handle_primary_clicked(
    GtkButton *button,
    void      *user_data
)
{
    struct wireless_network_row *row = user_data;

    primary_actions[choose_primary_action(row)](row);
}

static void
handle_password_activated(
    GtkPasswordEntry *entry,
    void             *user_data
)
{
    struct wireless_network_row *row = user_data;

    if (!is_connecting(row)) {
        connect(row);
    }
}

static void
handle_forget_clicked(
    GtkButton *button,
    void      *user_data
)
{
    struct wireless_network_row *row = user_data;

    row->handler->handle_forget(row->user_data, row->network);
}

/* ---- construction */

static GtkWidget *
create_button(
    const char *label_text,
    const char *css_class,
    GCallback   handle_clicked,
    void       *user_data
)
{
    GtkWidget *button = gtk_button_new_with_label(label_text);

    gtk_widget_add_css_class(button, css_class);
    g_signal_connect(button, "clicked", handle_clicked, user_data);

    return button;
}

static GtkWidget *
create_summary_texts(
    struct wireless_network_row *row
)
{
    GtkWidget *const lines[] = {row->name_label, row->status_label};
    GtkWidget       *texts   = widget_box_assemble(GTK_ORIENTATION_VERTICAL, 0, lines, G_N_ELEMENTS(lines));

    gtk_widget_set_hexpand(texts, TRUE);

    return texts;
}

static GtkWidget *
create_summary(
    struct wireless_network_row *row
)
{
    GtkWidget *const parts[] = {row->signal_icon, create_summary_texts(row), row->strength_label};

    return widget_box_assemble(GTK_ORIENTATION_HORIZONTAL, 8, parts, G_N_ELEMENTS(parts));
}

static GtkWidget *
create_button_line(
    struct wireless_network_row *row
)
{
    GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *spacing = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    gtk_widget_set_hexpand(spacing, TRUE);
    gtk_box_append(GTK_BOX(buttons), row->forget_button);
    gtk_box_append(GTK_BOX(buttons), spacing);
    gtk_box_append(GTK_BOX(buttons), row->primary_button);

    return buttons;
}

static void
create_detail_widgets(
    struct wireless_network_row *row
)
{
    row->message_label   = create_label("network-chooser-message");
    row->password_entry  = gtk_password_entry_new();
    row->automatic_check = gtk_check_button_new_with_label("Connect automatically");
    row->forget_button   = create_button("Forget", "network-chooser-secondary-button", G_CALLBACK(handle_forget_clicked), row);
    row->primary_button  = create_button("Connect", "network-chooser-primary-button", G_CALLBACK(handle_primary_clicked), row);

    gtk_label_set_wrap(GTK_LABEL(row->message_label), TRUE);
    gtk_check_button_set_active(GTK_CHECK_BUTTON(row->automatic_check), TRUE);
}

static void
prepare_detail_widgets(
    struct wireless_network_row *row
)
{
    gtk_widget_set_visible(row->message_label, FALSE);
    gtk_password_entry_set_show_peek_icon(GTK_PASSWORD_ENTRY(row->password_entry), TRUE);
    gtk_editable_set_max_width_chars(GTK_EDITABLE(row->password_entry), 1);
    g_object_set(row->password_entry, "placeholder-text", "Password", NULL);
    g_signal_connect(row->password_entry, "activate", G_CALLBACK(handle_password_activated), row);
}

static GtkWidget *
create_details(
    struct wireless_network_row *row
)
{
    create_detail_widgets(row);
    prepare_detail_widgets(row);

    GtkWidget *const parts[] = {row->message_label, row->password_entry, row->automatic_check, create_button_line(row)};
    GtkWidget       *details = widget_box_assemble(GTK_ORIENTATION_VERTICAL, 6, parts, G_N_ELEMENTS(parts));

    gtk_widget_add_css_class(details, "wireless-network-details");

    return details;
}

static void
create_summary_widgets(
    struct wireless_network_row *row
)
{
    row->signal_icon    = gtk_image_new();
    row->name_label     = create_label("wireless-network-name");
    row->status_label   = create_label("network-chooser-secondary-text");
    row->strength_label = create_label("network-chooser-secondary-text");
}

static GtkWidget *
create_list_row(
    struct wireless_network_row *row
)
{
    GtkWidget *list_row = g_object_ref_sink(gtk_list_box_row_new());

    create_summary_widgets(row);

    row->details = create_details(row);

    GtkWidget *const parts[] = {create_summary(row), row->details};

    gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(list_row), widget_box_assemble(GTK_ORIENTATION_VERTICAL, 6, parts, 2));
    gtk_widget_add_css_class(list_row, "wireless-network-row");

    return list_row;
}

struct wireless_network_row *
wireless_network_row_create(
    const struct wireless_network             *network,
    const struct wireless_network_row_handler *handler,
    void                                      *user_data
)
{
    struct wireless_network_row *row = g_new0(struct wireless_network_row, 1);

    row->network   = wireless_network_copy(network);
    row->handler   = handler;
    row->user_data = user_data;
    row->list_row  = create_list_row(row);

    refresh_row(row);

    return row;
}

void
wireless_network_row_destroy(
    struct wireless_network_row *row
)
{
    if (row == NULL) {
        return;
    }

    g_object_unref(row->list_row);
    wireless_network_free(row->network);
    g_free(row);
}

GtkWidget *
wireless_network_row_get_widget(
    struct wireless_network_row *row
)
{
    return row->list_row;
}

const struct wireless_network *
wireless_network_row_get_network(
    const struct wireless_network_row *row
)
{
    return row->network;
}

/* Becoming active ends any request for a password. */
void
wireless_network_row_update(
    struct wireless_network_row   *row,
    const struct wireless_network *network,
    bool                           device_is_connecting
)
{
    wireless_network_free(row->network);

    row->network              = wireless_network_copy(network);
    row->device_is_connecting = device_is_connecting;
    row->asks_for_password    = row->asks_for_password && !network->is_active;

    refresh_row(row);
}

/* Opening a row that asks for a password puts the cursor in the password field. */
void
wireless_network_row_set_expanded(
    struct wireless_network_row *row,
    bool                         is_expanded
)
{
    row->is_expanded = is_expanded;

    refresh_details(row);

    if (is_expanded && shows_password_field(row)) {
        gtk_widget_grab_focus(row->password_entry);
    }
}

bool
wireless_network_row_is_expanded(
    const struct wireless_network_row *row
)
{
    return row->is_expanded;
}

void
wireless_network_row_set_waiting(
    struct wireless_network_row *row,
    bool                         is_waiting
)
{
    row->is_waiting = is_waiting;

    refresh_row(row);
}

void
wireless_network_row_show_message(
    struct wireless_network_row *row,
    const char                  *message
)
{
    set_label_text(row->message_label, message);
    gtk_widget_set_visible(row->message_label, message[0] != '\0');
}

void
wireless_network_row_ask_for_password(
    struct wireless_network_row *row,
    const char                  *message
)
{
    row->asks_for_password = true;

    wireless_network_row_show_message(row, message);
    wireless_network_row_set_expanded(row, true);
}

void
wireless_network_row_set_position(
    struct wireless_network_row *row,
    guint                        position
)
{
    row->position = position;
}

guint
wireless_network_row_get_position(
    const struct wireless_network_row *row
)
{
    return row->position;
}
