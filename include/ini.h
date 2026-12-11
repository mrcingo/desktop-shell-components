#ifndef PROGRAM_CONFIGURATION_FILE_H
#define PROGRAM_CONFIGURATION_FILE_H

#include <stdbool.h>

/** A program's optional INI configuration file.
 *
 * Found like other XDG programs find theirs: the path given with --config,
 * else the first of
 *
 *   $XDG_CONFIG_HOME/ds/PROGRAM.ini
 *   $XDG_CONFIG_DIRS/ds/PROGRAM.ini   (/etc/xdg/...)
 *
 * that exists. Without any file every setting keeps its default. Invalid
 * values and unknown keys are reported with a warning naming the file and
 * key, and the default is used instead, so a mistake never stops a program.
 */

struct program_configuration_file;

/** One setting a group accepts, for reporting misspelt keys.
 *
 * A group name ending in "*", such as "app:*", stands for every group
 * starting with what comes before it, as in [app:Slack].
 */
struct program_configuration_key {
    const char *group_name;
    const char *key_name;
};

/** Loads a program's configuration file.
 *
 * \param program_name  the PROGRAM in PROGRAM.ini
 * \param override_path the --config file, or NULL
 * \return the configuration, never NULL; free it with
 *         program_configuration_file_destroy()
 */
struct program_configuration_file *program_configuration_file_load(const char *program_name, const char *override_path);

/** Frees configuration. NULL is ignored. */
void program_configuration_file_destroy(struct program_configuration_file *configuration);

/** Returns the file that was read, or NULL when the defaults are in use. */
const char *program_configuration_file_get_path(struct program_configuration_file *configuration);

/** Warns about every key that is not known.
 *
 * \param configuration the configuration to check
 * \param known_keys    the accepted keys, ending with a {NULL, NULL} entry
 */
void program_configuration_file_report_unknown_keys(
    struct program_configuration_file      *configuration,
    const struct program_configuration_key *known_keys
);

/** Lists the groups whose names start with a prefix.
 *
 * \param configuration the configuration to look in
 * \param prefix        the start of the group names, such as "app:"
 * \return the group names in file order; free them with g_strfreev()
 */
char **program_configuration_file_list_groups_with_prefix(struct program_configuration_file *configuration, const char *prefix);

/** Reads a text setting.
 *
 * \param configuration the configuration to read
 * \param group_name    the group of the setting
 * \param key_name      the key of the setting
 * \param default_value the value when the setting is missing
 * \return the value; free it with g_free()
 */
char *program_configuration_file_read_text(
    struct program_configuration_file *configuration,
    const char                        *group_name,
    const char                        *key_name,
    const char                        *default_value
);

/** Reads a boolean setting.
 *
 * \param configuration the configuration to read
 * \param group_name    the group of the setting
 * \param key_name      the key of the setting
 * \param default_value the value when the setting is missing or invalid
 * \return the value
 */
bool program_configuration_file_read_boolean(
    struct program_configuration_file *configuration,
    const char                        *group_name,
    const char                        *key_name,
    bool                               default_value
);

/** Reads an integer setting.
 *
 * Values outside [minimum, maximum] are reported and replaced by the
 * default.
 *
 * \param configuration the configuration to read
 * \param group_name    the group of the setting
 * \param key_name      the key of the setting
 * \param default_value the value when the setting is missing or invalid
 * \param minimum       the smallest accepted value
 * \param maximum       the largest accepted value
 * \return the value
 */
int program_configuration_file_read_integer(
    struct program_configuration_file *configuration,
    const char                        *group_name,
    const char                        *key_name,
    int                                default_value,
    int                                minimum,
    int                                maximum
);

/** Reads a setting that is one of a list of words.
 *
 * \param configuration the configuration to read
 * \param group_name    the group of the setting
 * \param key_name      the key of the setting
 * \param choices       the accepted values, NULL-terminated
 * \param default_index the index to return when the setting is missing or invalid
 * \return the index of the value in choices, or default_index
 */
int program_configuration_file_read_choice(
    struct program_configuration_file *configuration,
    const char                        *group_name,
    const char                        *key_name,
    const char *const                 *choices,
    int                                default_index
);

#endif
