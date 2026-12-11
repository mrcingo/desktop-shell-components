#ifndef NOTIFICATION_DAEMON_SETTINGS_H
#define NOTIFICATION_DAEMON_SETTINGS_H

#include <stdbool.h>

#include "notify-request.h"
#include "notify-rules.h"

/** Settings from notify.ini.
 *
 * Every one is optional; see notify.ini in the shipped examples for the
 * defaults.
 */

enum {
    NOTIFICATION_URGENCY_COUNT = NOTIFICATION_URGENCY_CRITICAL + 1,
};

struct notification_daemon_settings {
    enum notification_sound_choice sound_choice;
    int                            sound_volume_percent;
    int                            minimum_sound_interval_ms;
    char                          *sound_player_command;
    char                          *sound_file; // for low and normal urgency
    char                          *critical_sound_file;

    int  timeout_seconds[NOTIFICATION_URGENCY_COUNT]; // 0 for never
    int  history_size;
    bool starts_in_do_not_disturb;
    bool critical_sounds_during_do_not_disturb;

    /** A notification from the application in use arrives read and silent. */
    bool reads_while_in_application;
    /** Switching to an application marks its notifications read. */
    bool reads_on_switching_to_application;

    struct notification_rules *rules;
};

/** Loads the settings from notify.ini.
 *
 * \param override_path  the --config file, or NULL
 * \param data_directory the folder holding the shipped sounds
 * \return the settings; free them with notification_daemon_settings_destroy()
 */
struct notification_daemon_settings *notification_daemon_settings_load(const char *override_path, const char *data_directory);

/** Frees settings. NULL is ignored. */
void notification_daemon_settings_destroy(struct notification_daemon_settings *settings);

#endif
