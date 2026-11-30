/*
 * Shows the network chooser with made-up networks, in one state, for
 * checking its look without NetworkManager. Run it inside a headless
 * compositor, see development-tools/run-headless-compositor.sh.
 *
 * Usage: network-connection-chooser-widget-preview DATA_DIRECTORY [list|wrong-password|failed|off]
 */

#include <string.h>

#include "layer-shell-window.h"
#include "network-connection-chooser-widget.h"
#include "shared-style-sheets.h"

static const char                 *preview_data_directory;
static const char                 *preview_state_name = "list";
static struct shared_style_sheets *preview_style_sheets; // lives as long as the preview

static const struct {
    const char *name;
    unsigned    strength_percent;
    uint32_t    rsn_flags;
} made_up_access_points[] = {
    {"Riverside",    73, 0x188},
    {"Riverside-5G", 54, 0x188},
    {"Cafe Libre",   41, 0    },
    {"Office-Corp",  62, 0x288},
    {"Neighbours",   18, 0x488},
};

static void
ignore_switch(
    void *user_data,
    bool  is_enabled
)
{}

static void
ignore_connect(
    void                          *user_data,
    const struct wireless_network *network,
    const char                    *password,
    bool                           connects_automatically
)
{}

static void
ignore_network(
    void                          *user_data,
    const struct wireless_network *network
)
{}

static void
ignore_profile(
    void                                    *user_data,
    const struct network_connection_profile *profile
)
{}

static void
ignore_request(
    void *user_data
)
{}

static const struct network_connection_chooser_handler ignoring_handler = {
    .handle_wireless_switched   = ignore_switch,
    .handle_wireless_connect    = ignore_connect,
    .handle_wireless_disconnect = ignore_network,
    .handle_wireless_forget     = ignore_network,
    .handle_profile_toggle      = ignore_profile,
    .handle_scan                = ignore_request,
    .handle_open_settings       = ignore_request,
};

static void
clear_access_point(
    void *element
)
{
    struct wireless_access_point_reading *access_point = element;

    g_free((char *)access_point->object_path);
    g_bytes_unref(access_point->ssid);
}

static void
add_made_up_access_point(
    GArray *access_points,
    size_t  index
)
{
    const char *name = made_up_access_points[index].name;

    struct wireless_access_point_reading access_point = {
        .object_path      = g_strdup_printf("/access-point/%zu", index),
        .ssid             = g_bytes_new(name, strlen(name)),
        .strength_percent = made_up_access_points[index].strength_percent,
        .flags            = made_up_access_points[index].rsn_flags != 0,
        .rsn_flags        = made_up_access_points[index].rsn_flags,
    };

    g_array_append_val(access_points, access_point);
}

static GArray *
make_up_access_points(void)
{
    GArray *access_points = g_array_new(FALSE, TRUE, sizeof(struct wireless_access_point_reading));

    g_array_set_clear_func(access_points, clear_access_point);

    for (size_t i = 0; i < G_N_ELEMENTS(made_up_access_points); i++) {
        add_made_up_access_point(access_points, i);
    }

    return access_points;
}

static void
add_made_up_profile(
    GPtrArray  *profiles,
    const char *settings_path,
    const char *settings_text
)
{
    g_autoptr(GVariant) settings = g_variant_ref_sink(g_variant_new_parsed(settings_text));

    g_ptr_array_add(profiles, network_connection_profile_from_settings(settings_path, settings));
}

static GPtrArray *
make_up_profiles(void)
{
    GPtrArray *profiles = g_ptr_array_new_with_free_func((GDestroyNotify)network_connection_profile_free);

    add_made_up_profile(
        profiles,
        "/settings/1",
        "{'connection': {'id': <'Riverside'>, 'type': <'802-11-wireless'>},"
        " '802-11-wireless': {'ssid': <[byte 0x52, 0x69, 0x76, 0x65, 0x72, 0x73, 0x69, 0x64, 0x65]>}}"
    );
    add_made_up_profile(profiles, "/settings/2", "{'connection': {'id': <'Wired connection 1'>, 'type': <'802-3-ethernet'>}}");
    add_made_up_profile(profiles, "/settings/3", "{'connection': {'id': <'Work VPN'>, 'type': <'wireguard'>}}");

    return profiles;
}

static void
make_up_overview(
    struct network_connection_overview *overview,
    bool                                wireless_enabled
)
{
    g_autoptr(GPtrArray) profiles = make_up_profiles();

    struct network_wireless_device_reading reading = {
        .service_is_running        = true,
        .wireless_enabled          = wireless_enabled,
        .wireless_hardware_enabled = true,
        .device_path               = "/device/2",
        .device_state              = 100,
        .active_access_point_path  = "/access-point/0",
        .access_points             = make_up_access_points(),
    };

    network_connection_overview_build(overview, &reading, profiles);
    g_array_unref(reading.access_points);
}

static void
report_about_second_network(
    struct network_connection_chooser      *chooser,
    enum network_connection_attempt_outcome outcome,
    const char                             *message
)
{
    g_autoptr(GBytes) name = g_bytes_new("Riverside-5G", 12);
    g_autofree char  *key  = wireless_network_identity_key(name);

    network_connection_chooser_report_attempt(chooser, key, outcome, message);
}

static void
show_wrong_password_state(
    struct network_connection_chooser *chooser
)
{
    report_about_second_network(chooser, NETWORK_CONNECTION_ATTEMPT_NEEDS_PASSWORD, "The password is wrong");
}

static void
show_failed_state(
    struct network_connection_chooser *chooser
)
{
    report_about_second_network(chooser, NETWORK_CONNECTION_ATTEMPT_FAILED, "The network did not answer");
    network_connection_chooser_report_problem(chooser, "Not allowed to change the network settings");
}

static const struct {
    const char *state_name;
    void (*show_state)(struct network_connection_chooser *chooser);
} preview_states[] = {
    {"wrong-password", show_wrong_password_state},
    {"failed",         show_failed_state        },
};

static void
apply_preview_state(
    struct network_connection_chooser *chooser
)
{
    for (size_t i = 0; i < G_N_ELEMENTS(preview_states); i++) {
        if (strcmp(preview_state_name, preview_states[i].state_name) == 0) {
            preview_states[i].show_state(chooser);
        }
    }
}

static GtkWindow *
create_preview_window(
    GtkApplication *application
)
{
    const struct layer_shell_window_options window_options = {
        .surface_namespace = "network-connection-chooser-widget-preview",
        .layer             = GTK_LAYER_SHELL_LAYER_OVERLAY,
        .anchored_edges    = LAYER_SHELL_WINDOW_ALL_EDGES,
        .space_reservation = LAYER_SHELL_WINDOW_IGNORE_OTHER_RESERVATIONS,
        .keyboard_mode     = GTK_LAYER_SHELL_KEYBOARD_MODE_EXCLUSIVE,
    };

    GtkWindow *window = layer_shell_window_create(application, &window_options);

    gtk_widget_add_css_class(GTK_WIDGET(window), "network-connection-chooser-overlay");

    return window;
}

/* Where the program puts it below a top bar near the right edge. */
static void
place_panel(
    GtkWidget *panel
)
{
    gtk_widget_set_halign(panel, GTK_ALIGN_END);
    gtk_widget_set_valign(panel, GTK_ALIGN_START);
    gtk_widget_set_margin_top(panel, 28);
    gtk_widget_set_margin_end(panel, 4);
}

static void
show_made_up_overview(
    struct network_connection_chooser *chooser
)
{
    struct network_connection_overview overview = {0};

    make_up_overview(&overview, strcmp(preview_state_name, "off") != 0);
    network_connection_chooser_show_overview(chooser, &overview);
    network_connection_overview_clear(&overview);
    apply_preview_state(chooser);
}

static void
handle_activate(
    GtkApplication *application,
    void           *user_data
)
{
    struct network_connection_chooser *chooser = network_connection_chooser_create(360, &ignoring_handler, NULL);
    GtkWindow                         *window  = create_preview_window(application);

    preview_style_sheets = shared_style_sheets_create(
        gdk_display_get_default(),
        preview_data_directory,
        "network-connection-chooser",
        NULL
    );

    show_made_up_overview(chooser);
    place_panel(network_connection_chooser_get_widget(chooser));
    gtk_window_set_child(window, network_connection_chooser_get_widget(chooser));
    gtk_window_present(window);
}

int
main(
    int   argument_count,
    char *arguments[]
)
{
    GtkApplication *application = gtk_application_new(NULL, G_APPLICATION_NON_UNIQUE);

    preview_data_directory = argument_count > 1 ? arguments[1] : ".";
    preview_state_name     = argument_count > 2 ? arguments[2] : "list";

    g_signal_connect(application, "activate", G_CALLBACK(handle_activate), NULL);

    return g_application_run(G_APPLICATION(application), 0, NULL);
}
