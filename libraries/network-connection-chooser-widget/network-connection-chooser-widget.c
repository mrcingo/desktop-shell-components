#include "network-connection-chooser-widget.h"
#include "network-profile-row-widget.h"
#include "widget-box-assembly.h"
#include "wireless-network-row-widget.h"

static const char wireless_row_data_key[] = "wireless-network-row";
static const char profile_row_data_key[]  = "network-profile-row";

/* The list scrolls beyond this height. */
static const int maximum_list_height = 480;

struct network_connection_chooser {
    GtkWidget *panel; // a reference is held
    GtkWidget *wireless_switch;
    GtkWidget *wireless_state_label;
    GtkWidget *wireless_scroller;
    GtkWidget *wireless_list;
    GtkWidget *profile_heading;
    GtkWidget *profile_list;
    GtkWidget *problem_label;

    GHashTable *wireless_rows; // network key: struct wireless_network_row
    GHashTable *profile_rows;  // settings path: struct network_profile_row
    bool        is_updating_switch;

    const struct network_connection_chooser_handler *handler;
    void                                            *user_data;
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

    gtk_widget_set_visible(label, text[0] != '\0');
}

static GtkWidget *
create_label(
    const char *text,
    const char *css_class
)
{
    GtkWidget *label = gtk_label_new(text);

    gtk_label_set_xalign(GTK_LABEL(label), 0);
    gtk_label_set_wrap(GTK_LABEL(label), TRUE);
    gtk_widget_add_css_class(label, css_class);

    return label;
}

char *
network_connection_chooser_wireless_attempt_key(
    const struct wireless_network *network
)
{
    return wireless_network_identity_key(network->ssid);
}

char *
network_connection_chooser_profile_attempt_key(
    const struct network_connection_profile *profile
)
{
    return g_strdup(profile->settings_path);
}

/* ---- Wi-Fi state line */

static bool
service_is_missing(
    const struct network_connection_overview *overview
)
{
    return !overview->service_is_running;
}

static bool
has_no_wireless_device(
    const struct network_connection_overview *overview
)
{
    return overview->wireless_device_path == NULL;
}

static bool
is_blocked_by_hardware(
    const struct network_connection_overview *overview
)
{
    return !overview->wireless_hardware_enabled;
}

static bool
is_turned_off(
    const struct network_connection_overview *overview
)
{
    return !overview->wireless_enabled;
}

static bool
has_found_nothing(
    const struct network_connection_overview *overview
)
{
    return overview->wireless_networks->len == 0;
}

/* The first that applies is shown. */
static const struct {
    bool (*applies)(const struct network_connection_overview *overview);
    const char *text;
} wireless_states[] = {
    {service_is_missing,     "NetworkManager is not running"                   },
    {has_no_wireless_device, "No Wi-Fi adapter"                                },
    {is_blocked_by_hardware, "Wi-Fi is off: airplane mode or a hardware switch"},
    {is_turned_off,          "Wi-Fi is off"                                    },
    {has_found_nothing,      "Looking for networks..."                         },
};

static const char *
describe_wireless_state(
    const struct network_connection_overview *overview
)
{
    for (size_t i = 0; i < G_N_ELEMENTS(wireless_states); i++) {
        if (wireless_states[i].applies(overview)) {
            return wireless_states[i].text;
        }
    }

    return "";
}

static bool
wireless_can_be_switched(
    const struct network_connection_overview *overview
)
{
    if (service_is_missing(overview)) {
        return false;
    }

    return overview->wireless_hardware_enabled;
}

/* Setting the switch here is not the person switching it. */
static void
update_switch(
    struct network_connection_chooser        *chooser,
    const struct network_connection_overview *overview
)
{
    chooser->is_updating_switch = true;

    gtk_switch_set_active(GTK_SWITCH(chooser->wireless_switch), overview->wireless_enabled);
    gtk_widget_set_sensitive(chooser->wireless_switch, wireless_can_be_switched(overview));

    chooser->is_updating_switch = false;
}

static void
update_wireless_state(
    struct network_connection_chooser        *chooser,
    const struct network_connection_overview *overview
)
{
    bool shows_networks = overview->wireless_enabled && overview->wireless_device_path != NULL;

    set_label_text(chooser->wireless_state_label, describe_wireless_state(overview));
    gtk_widget_set_visible(chooser->wireless_scroller, shows_networks);
}

/* ---- Wi-Fi rows */

static struct wireless_network_row *
find_wireless_row(
    struct network_connection_chooser *chooser,
    const struct wireless_network     *network
)
{
    g_autofree char *key = network_connection_chooser_wireless_attempt_key(network);

    return g_hash_table_lookup(chooser->wireless_rows, key);
}

static void
handle_row_connect(
    void                          *user_data,
    const struct wireless_network *network,
    const char                    *password,
    bool                           connects_automatically
)
{
    struct network_connection_chooser *chooser = user_data;

    wireless_network_row_set_waiting(find_wireless_row(chooser, network), true);
    chooser->handler->handle_wireless_connect(chooser->user_data, network, password, connects_automatically);
}

static void
handle_row_disconnect(
    void                          *user_data,
    const struct wireless_network *network
)
{
    struct network_connection_chooser *chooser = user_data;

    chooser->handler->handle_wireless_disconnect(chooser->user_data, network);
}

static void
handle_row_forget(
    void                          *user_data,
    const struct wireless_network *network
)
{
    struct network_connection_chooser *chooser = user_data;

    wireless_network_row_set_expanded(find_wireless_row(chooser, network), false);
    chooser->handler->handle_wireless_forget(chooser->user_data, network);
}

static void
handle_row_open_settings(
    void *user_data
)
{
    struct network_connection_chooser *chooser = user_data;

    chooser->handler->handle_open_settings(chooser->user_data);
}

static const struct wireless_network_row_handler wireless_row_handler = {
    .handle_connect       = handle_row_connect,
    .handle_disconnect    = handle_row_disconnect,
    .handle_forget        = handle_row_forget,
    .handle_open_settings = handle_row_open_settings,
};

static struct wireless_network_row *
add_wireless_row(
    struct network_connection_chooser *chooser,
    const struct wireless_network     *network,
    const char                        *key
)
{
    struct wireless_network_row *row    = wireless_network_row_create(network, &wireless_row_handler, chooser);
    GtkWidget                   *widget = wireless_network_row_get_widget(row);

    g_object_set_data(G_OBJECT(widget), wireless_row_data_key, row);
    g_hash_table_insert(chooser->wireless_rows, g_strdup(key), row);
    gtk_list_box_append(GTK_LIST_BOX(chooser->wireless_list), widget);

    return row;
}

static struct wireless_network_row *
find_or_add_wireless_row(
    struct network_connection_chooser *chooser,
    const struct wireless_network     *network,
    const char                        *key
)
{
    struct wireless_network_row *row = g_hash_table_lookup(chooser->wireless_rows, key);

    if (row == NULL) {
        row = add_wireless_row(chooser, network, key);
    }

    return row;
}

static void
show_wireless_network(
    struct network_connection_chooser        *chooser,
    const struct network_connection_overview *overview,
    guint                                     position,
    GHashTable                               *seen_keys
)
{
    const struct wireless_network *network = g_ptr_array_index(overview->wireless_networks, position);
    char                          *key     = network_connection_chooser_wireless_attempt_key(network);
    struct wireless_network_row   *row     = find_or_add_wireless_row(chooser, network, key);

    wireless_network_row_update(row, network, overview->wireless_is_connecting);
    wireless_network_row_set_position(row, position);
    g_hash_table_add(seen_keys, key);
}

/* An open row stays while its network is briefly out of reach, so a typed password is not lost. */
static bool
keeps_wireless_row(
    GHashTable                        *seen_keys,
    const char                        *key,
    const struct wireless_network_row *row
)
{
    if (g_hash_table_contains(seen_keys, key)) {
        return true;
    }

    return wireless_network_row_is_expanded(row);
}

static void
remove_wireless_row_unless_kept(
    struct network_connection_chooser *chooser,
    GHashTableIter                    *rows,
    GHashTable                        *seen_keys,
    const char                        *key,
    struct wireless_network_row       *row
)
{
    if (keeps_wireless_row(seen_keys, key, row)) {
        return;
    }

    gtk_list_box_remove(GTK_LIST_BOX(chooser->wireless_list), wireless_network_row_get_widget(row));
    g_hash_table_iter_remove(rows);
}

static void
remove_unseen_wireless_rows(
    struct network_connection_chooser *chooser,
    GHashTable                        *seen_keys
)
{
    GHashTableIter rows;
    void          *key = NULL;
    void          *row = NULL;

    g_hash_table_iter_init(&rows, chooser->wireless_rows);

    while (g_hash_table_iter_next(&rows, &key, &row)) {
        remove_wireless_row_unless_kept(chooser, &rows, seen_keys, key, row);
    }
}

static void
update_wireless_rows(
    struct network_connection_chooser        *chooser,
    const struct network_connection_overview *overview
)
{
    g_autoptr(GHashTable) seen_keys = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);

    for (guint i = 0; i < overview->wireless_networks->len; i++) {
        show_wireless_network(chooser, overview, i, seen_keys);
    }

    remove_unseen_wireless_rows(chooser, seen_keys);
    gtk_list_box_invalidate_sort(GTK_LIST_BOX(chooser->wireless_list));
}

static int
compare_wireless_rows(
    GtkListBoxRow *first,
    GtkListBoxRow *second,
    void          *user_data
)
{
    const struct wireless_network_row *first_row  = g_object_get_data(G_OBJECT(first), wireless_row_data_key);
    const struct wireless_network_row *second_row = g_object_get_data(G_OBJECT(second), wireless_row_data_key);

    guint first_position  = wireless_network_row_get_position(first_row);
    guint second_position = wireless_network_row_get_position(second_row);

    return (first_position > second_position) - (first_position < second_position);
}

static void
collapse_wireless_rows(
    struct network_connection_chooser *chooser
)
{
    GHashTableIter rows;
    void          *row = NULL;

    g_hash_table_iter_init(&rows, chooser->wireless_rows);

    while (g_hash_table_iter_next(&rows, NULL, &row)) {
        wireless_network_row_set_expanded(row, false);
    }
}

/* One open row at a time; activating the open one closes it. */
static void
handle_wireless_row_activated(
    GtkListBox    *list,
    GtkListBoxRow *list_row,
    void          *user_data
)
{
    struct wireless_network_row *row         = g_object_get_data(G_OBJECT(list_row), wireless_row_data_key);
    bool                         will_expand = !wireless_network_row_is_expanded(row);

    collapse_wireless_rows(user_data);
    wireless_network_row_set_expanded(row, will_expand);
}

/* ---- wired and VPN rows */

static bool
is_listed_profile(
    const struct network_connection_profile *profile
)
{
    if (profile->kind == NETWORK_PROFILE_KIND_WIRED) {
        return true;
    }

    return profile->kind == NETWORK_PROFILE_KIND_VIRTUAL_PRIVATE_NETWORK;
}

static struct network_profile_row *
add_profile_row(
    struct network_connection_chooser       *chooser,
    const struct network_connection_profile *profile
)
{
    struct network_profile_row *row    = network_profile_row_create(profile);
    GtkWidget                  *widget = network_profile_row_get_widget(row);

    g_object_set_data(G_OBJECT(widget), profile_row_data_key, row);
    g_hash_table_insert(chooser->profile_rows, g_strdup(profile->settings_path), row);
    gtk_list_box_append(GTK_LIST_BOX(chooser->profile_list), widget);

    return row;
}

static struct network_profile_row *
find_or_add_profile_row(
    struct network_connection_chooser       *chooser,
    const struct network_connection_profile *profile
)
{
    struct network_profile_row *row = g_hash_table_lookup(chooser->profile_rows, profile->settings_path);

    if (row == NULL) {
        row = add_profile_row(chooser, profile);
    }

    return row;
}

static void
show_profile(
    struct network_connection_chooser       *chooser,
    const struct network_connection_profile *profile,
    guint                                    position,
    GHashTable                              *seen_keys
)
{
    struct network_profile_row *row = find_or_add_profile_row(chooser, profile);

    network_profile_row_update(row, profile);
    network_profile_row_set_position(row, position);
    g_hash_table_add(seen_keys, g_strdup(profile->settings_path));
}

static void
remove_profile_row_unless_seen(
    struct network_connection_chooser *chooser,
    GHashTableIter                    *rows,
    GHashTable                        *seen_keys,
    const char                        *key,
    struct network_profile_row        *row
)
{
    if (g_hash_table_contains(seen_keys, key)) {
        return;
    }

    gtk_list_box_remove(GTK_LIST_BOX(chooser->profile_list), network_profile_row_get_widget(row));
    g_hash_table_iter_remove(rows);
}

static void
remove_unseen_profile_rows(
    struct network_connection_chooser *chooser,
    GHashTable                        *seen_keys
)
{
    GHashTableIter rows;
    void          *key = NULL;
    void          *row = NULL;

    g_hash_table_iter_init(&rows, chooser->profile_rows);

    while (g_hash_table_iter_next(&rows, &key, &row)) {
        remove_profile_row_unless_seen(chooser, &rows, seen_keys, key, row);
    }
}

static void
show_listed_profiles(
    struct network_connection_chooser *chooser,
    GPtrArray                         *profiles,
    GHashTable                        *seen_keys
)
{
    for (guint i = 0; i < profiles->len; i++) {
        const struct network_connection_profile *profile = g_ptr_array_index(profiles, i);

        if (is_listed_profile(profile)) {
            show_profile(chooser, profile, i, seen_keys);
        }
    }
}

static void
update_profile_rows(
    struct network_connection_chooser        *chooser,
    const struct network_connection_overview *overview
)
{
    g_autoptr(GHashTable) seen_keys = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);

    show_listed_profiles(chooser, overview->profiles, seen_keys);
    remove_unseen_profile_rows(chooser, seen_keys);
    gtk_list_box_invalidate_sort(GTK_LIST_BOX(chooser->profile_list));
    gtk_widget_set_visible(chooser->profile_heading, g_hash_table_size(chooser->profile_rows) > 0);
    gtk_widget_set_visible(chooser->profile_list, g_hash_table_size(chooser->profile_rows) > 0);
}

static int
compare_profile_rows(
    GtkListBoxRow *first,
    GtkListBoxRow *second,
    void          *user_data
)
{
    const struct network_profile_row *first_row  = g_object_get_data(G_OBJECT(first), profile_row_data_key);
    const struct network_profile_row *second_row = g_object_get_data(G_OBJECT(second), profile_row_data_key);

    guint first_position  = network_profile_row_get_position(first_row);
    guint second_position = network_profile_row_get_position(second_row);

    return (first_position > second_position) - (first_position < second_position);
}

static void
handle_profile_row_activated(
    GtkListBox    *list,
    GtkListBoxRow *list_row,
    void          *user_data
)
{
    struct network_connection_chooser *chooser = user_data;
    struct network_profile_row        *row     = g_object_get_data(G_OBJECT(list_row), profile_row_data_key);

    network_profile_row_show_message(row, "");
    network_profile_row_set_waiting(row, true);
    chooser->handler->handle_profile_toggle(chooser->user_data, network_profile_row_get_profile(row));
}

/* ---- header and footer */

static void
handle_switch_changed(
    GObject    *wireless_switch,
    GParamSpec *property,
    void       *user_data
)
{
    struct network_connection_chooser *chooser = user_data;

    if (chooser->is_updating_switch) {
        return;
    }

    chooser->handler->handle_wireless_switched(chooser->user_data, gtk_switch_get_active(GTK_SWITCH(wireless_switch)));
}

static void
handle_scan_clicked(
    GtkButton *button,
    void      *user_data
)
{
    struct network_connection_chooser *chooser = user_data;

    chooser->handler->handle_scan(chooser->user_data);
}

static void
handle_settings_clicked(
    GtkButton *button,
    void      *user_data
)
{
    struct network_connection_chooser *chooser = user_data;

    chooser->handler->handle_open_settings(chooser->user_data);
}

static GtkWidget *
create_header(
    struct network_connection_chooser *chooser
)
{
    GtkWidget *title = create_label("Wi-Fi", "network-chooser-heading");

    chooser->wireless_switch = gtk_switch_new();

    gtk_widget_set_hexpand(title, TRUE);
    gtk_widget_set_valign(chooser->wireless_switch, GTK_ALIGN_CENTER);
    g_signal_connect(chooser->wireless_switch, "notify::active", G_CALLBACK(handle_switch_changed), chooser);

    GtkWidget *const parts[] = {title, chooser->wireless_switch};

    return widget_box_assemble(GTK_ORIENTATION_HORIZONTAL, 8, parts, G_N_ELEMENTS(parts));
}

static GtkWidget *
create_list(
    GtkListBoxSortFunc compare_rows,
    GCallback          handle_row_activated,
    void              *user_data
)
{
    GtkWidget *list = gtk_list_box_new();

    gtk_list_box_set_selection_mode(GTK_LIST_BOX(list), GTK_SELECTION_NONE);
    gtk_list_box_set_sort_func(GTK_LIST_BOX(list), compare_rows, NULL, NULL);
    g_signal_connect(list, "row-activated", handle_row_activated, user_data);
    gtk_widget_add_css_class(list, "network-chooser-list");

    return list;
}

static GtkWidget *
create_wireless_scroller(
    struct network_connection_chooser *chooser
)
{
    GtkWidget *scroller = gtk_scrolled_window_new();

    chooser->wireless_list = create_list(compare_wireless_rows, G_CALLBACK(handle_wireless_row_activated), chooser);

    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroller), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(scroller), TRUE);
    gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(scroller), maximum_list_height);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroller), chooser->wireless_list);

    return scroller;
}

static GtkWidget *
create_button(
    const char *label_text,
    GCallback   handle_clicked,
    void       *user_data
)
{
    GtkWidget *button = gtk_button_new_with_label(label_text);

    g_signal_connect(button, "clicked", handle_clicked, user_data);

    return button;
}

static GtkWidget *
create_footer(
    struct network_connection_chooser *chooser
)
{
    GtkWidget *settings_button = create_button("Network settings", G_CALLBACK(handle_settings_clicked), chooser);
    GtkWidget *scan_button     = create_button("Scan", G_CALLBACK(handle_scan_clicked), chooser);

    gtk_widget_set_hexpand(settings_button, TRUE);
    gtk_widget_set_halign(settings_button, GTK_ALIGN_START);

    GtkWidget *const parts[] = {settings_button, scan_button};

    return widget_box_assemble(GTK_ORIENTATION_HORIZONTAL, 6, parts, G_N_ELEMENTS(parts));
}

static void
create_sections(
    struct network_connection_chooser *chooser
)
{
    chooser->wireless_state_label = create_label("", "network-chooser-secondary-text");
    chooser->wireless_scroller    = create_wireless_scroller(chooser);
    chooser->profile_heading      = create_label("Other connections", "network-chooser-heading");
    chooser->profile_list         = create_list(compare_profile_rows, G_CALLBACK(handle_profile_row_activated), chooser);
    chooser->problem_label        = create_label("", "network-chooser-message");
}

static void
assemble_panel(
    struct network_connection_chooser *chooser
)
{
    GtkWidget *const parts[] = {
        create_header(chooser),
        chooser->wireless_state_label,
        chooser->wireless_scroller,
        chooser->profile_heading,
        chooser->profile_list,
        chooser->problem_label,
        create_footer(chooser),
    };

    for (size_t i = 0; i < G_N_ELEMENTS(parts); i++) {
        gtk_box_append(GTK_BOX(chooser->panel), parts[i]);
    }
}

static GtkWidget *
create_panel(
    int width
)
{
    GtkWidget *panel = g_object_ref_sink(gtk_box_new(GTK_ORIENTATION_VERTICAL, 6));

    gtk_widget_set_size_request(panel, width, -1);
    gtk_widget_add_css_class(panel, "network-connection-chooser");

    return panel;
}

/* ---- public */

struct network_connection_chooser *
network_connection_chooser_create(
    int                                              width,
    const struct network_connection_chooser_handler *handler,
    void                                            *user_data
)
{
    struct network_connection_chooser *chooser = g_new0(struct network_connection_chooser, 1);

    *chooser = (struct network_connection_chooser){
        .panel         = create_panel(width),
        .wireless_rows = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, (GDestroyNotify)wireless_network_row_destroy),
        .profile_rows  = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, (GDestroyNotify)network_profile_row_destroy),
        .handler       = handler,
        .user_data     = user_data,
    };

    create_sections(chooser);
    assemble_panel(chooser);
    network_connection_chooser_report_problem(chooser, "");

    return chooser;
}

/* The rows hold references to their widgets, so they go after the panel. */
void
network_connection_chooser_destroy(
    struct network_connection_chooser *chooser
)
{
    if (chooser == NULL) {
        return;
    }

    g_object_unref(chooser->panel);
    g_hash_table_unref(chooser->wireless_rows);
    g_hash_table_unref(chooser->profile_rows);
    g_free(chooser);
}

GtkWidget *
network_connection_chooser_get_widget(
    struct network_connection_chooser *chooser
)
{
    return chooser->panel;
}

void
network_connection_chooser_show_overview(
    struct network_connection_chooser        *chooser,
    const struct network_connection_overview *overview
)
{
    update_switch(chooser, overview);
    update_wireless_state(chooser, overview);
    update_wireless_rows(chooser, overview);
    update_profile_rows(chooser, overview);
}

static void
report_wireless_attempt(
    struct wireless_network_row            *row,
    enum network_connection_attempt_outcome outcome,
    const char                             *message
)
{
    wireless_network_row_set_waiting(row, false);

    if (outcome == NETWORK_CONNECTION_ATTEMPT_NEEDS_PASSWORD) {
        wireless_network_row_ask_for_password(row, message);
        return;
    }

    wireless_network_row_show_message(row, outcome == NETWORK_CONNECTION_ATTEMPT_CONNECTED ? "" : message);
}

static void
report_profile_attempt(
    struct network_profile_row             *row,
    enum network_connection_attempt_outcome outcome,
    const char                             *message
)
{
    network_profile_row_set_waiting(row, false);
    network_profile_row_show_message(row, outcome == NETWORK_CONNECTION_ATTEMPT_CONNECTED ? "" : message);
}

/* Attempts for rows that have gone meanwhile are dropped. */
void
network_connection_chooser_report_attempt(
    struct network_connection_chooser      *chooser,
    const char                             *attempt_key,
    enum network_connection_attempt_outcome outcome,
    const char                             *message
)
{
    struct wireless_network_row *wireless_row = g_hash_table_lookup(chooser->wireless_rows, attempt_key);
    struct network_profile_row  *profile_row  = g_hash_table_lookup(chooser->profile_rows, attempt_key);

    if (wireless_row != NULL) {
        report_wireless_attempt(wireless_row, outcome, message);
    }

    if (profile_row != NULL) {
        report_profile_attempt(profile_row, outcome, message);
    }
}

void
network_connection_chooser_report_problem(
    struct network_connection_chooser *chooser,
    const char                        *message
)
{
    set_label_text(chooser->problem_label, message);
}

void
network_connection_chooser_focus(
    struct network_connection_chooser *chooser
)
{
    gtk_widget_child_focus(chooser->wireless_list, GTK_DIR_TAB_FORWARD);
}
