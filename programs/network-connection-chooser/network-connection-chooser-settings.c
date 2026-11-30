#include <glib.h>

#include "network-connection-chooser-settings.h"
#include "program-configuration-file.h"

enum {
    NARROWEST_PANEL = 240,
    WIDEST_PANEL    = 1200,
};

static const struct program_configuration_key known_keys[] = {
    {"panel",      "width"           },
    {"panel",      "scan-on-open"    },
    {"panel",      "settings-command"},
    {"appearance", "follow-sway-bar" },
    {NULL,         NULL              },
};

static void
read_settings(
    struct network_connection_chooser_settings *settings,
    struct program_configuration_file          *configuration
)
{
    settings->panel_width = program_configuration_file_read_integer(
        configuration,
        "panel",
        "width",
        360,
        NARROWEST_PANEL,
        WIDEST_PANEL
    );
    settings->scans_on_open    = program_configuration_file_read_boolean(configuration, "panel", "scan-on-open", true);
    settings->settings_command = program_configuration_file_read_text(
        configuration,
        "panel",
        "settings-command",
        "nm-connection-editor"
    );
    settings->follows_sway_bar = program_configuration_file_read_boolean(configuration, "appearance", "follow-sway-bar", true);
}

struct network_connection_chooser_settings *
network_connection_chooser_settings_load(
    const char *override_path
)
{
    struct program_configuration_file *configuration = program_configuration_file_load(
        "network-connection-chooser",
        override_path
    );
    struct network_connection_chooser_settings *settings = g_new0(struct network_connection_chooser_settings, 1);

    program_configuration_file_report_unknown_keys(configuration, known_keys);
    read_settings(settings, configuration);
    program_configuration_file_destroy(configuration);

    return settings;
}

void
network_connection_chooser_settings_destroy(
    struct network_connection_chooser_settings *settings
)
{
    if (settings == NULL) {
        return;
    }

    g_free(settings->settings_command);
    g_free(settings);
}
