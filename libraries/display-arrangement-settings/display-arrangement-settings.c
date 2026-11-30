#include <glib.h>

#include "display-arrangement-settings.h"
#include "program-configuration-file.h"

static const struct program_configuration_key known_keys[] = {
    {"keeper",     "restore-locked-arrangements"  },
    {"keeper",     "restore-unlocked-arrangements"},
    {"editor",     "snap-distance"                },
    {"appearance", "follow-sway-bar"              },
    {NULL,         NULL                           },
};

static void
read_settings(
    struct display_arrangement_settings *settings,
    struct program_configuration_file   *configuration
)
{
    settings->restores_locked_arrangements = program_configuration_file_read_boolean(
        configuration,
        "keeper",
        "restore-locked-arrangements",
        true
    );
    settings->restores_unlocked_arrangements = program_configuration_file_read_boolean(
        configuration,
        "keeper",
        "restore-unlocked-arrangements",
        true
    );
    settings->snap_distance    = program_configuration_file_read_integer(configuration, "editor", "snap-distance", 16, 0, 200);
    settings->follows_sway_bar = program_configuration_file_read_boolean(configuration, "appearance", "follow-sway-bar", true);
}

struct display_arrangement_settings *
display_arrangement_settings_load(
    const char *override_path
)
{
    struct program_configuration_file   *configuration = program_configuration_file_load("display-arrangement", override_path);
    struct display_arrangement_settings *settings      = g_new0(struct display_arrangement_settings, 1);

    read_settings(settings, configuration);
    program_configuration_file_report_unknown_keys(configuration, known_keys);
    program_configuration_file_destroy(configuration);

    return settings;
}

void
display_arrangement_settings_destroy(
    struct display_arrangement_settings *settings
)
{
    g_free(settings);
}
