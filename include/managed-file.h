#ifndef MANAGED_FILE_WRITING_H
#define MANAGED_FILE_WRITING_H

#include <glib.h>

/** Keeps program-written files up to date without overwriting the user's.
 *
 * Writes files in the user's configuration directory:
 *
 *   - a managed file is written only when it does not exist yet or its
 *     first line is the program's marker;
 *   - it is replaced atomically (a temporary file in the same directory,
 *     then a rename), mode 0644, and only when its contents change;
 *   - symbolic links are never written through, and nothing is written
 *     outside the configuration directory, even through linked folders.
 *
 * Nothing here needs, or uses, any privilege.
 */

enum managed_file_outcome {
    MANAGED_FILE_WRITTEN,
    MANAGED_FILE_UNCHANGED,
    MANAGED_FILE_LEFT_TO_USER, // the user's own file, a symbolic link or unreadable settings: not touched
    MANAGED_FILE_FAILED,       // error says why
    MANAGED_FILE_REMOVED,      // only from managed_file_remove
};

/** Writes a managed file, creating missing folders.
 *
 * \param configuration_directory the user's configuration directory
 * \param relative_path           the file inside it; not absolute, without ".."
 * \param marker_line             the first line, marking the file as managed
 * \param contents                what follows the marker line and a newline
 * \param error                   set when the outcome is MANAGED_FILE_FAILED
 * \return the outcome
 */
enum managed_file_outcome managed_file_write(
    const char *configuration_directory,
    const char *relative_path,
    const char *marker_line,
    const char *contents,
    GError    **error
);

/** Removes a managed file that is no longer wanted.
 *
 * Only a file that carries marker_line as its first line and is not a
 * symbolic link is removed.
 *
 * \param configuration_directory the user's configuration directory
 * \param relative_path           the file inside it
 * \param marker_line             the first line a managed file carries
 * \param error                   set when the outcome is MANAGED_FILE_FAILED
 * \return MANAGED_FILE_REMOVED, MANAGED_FILE_UNCHANGED for a missing file,
 *         MANAGED_FILE_LEFT_TO_USER for someone else's, or MANAGED_FILE_FAILED
 */
enum managed_file_outcome
managed_file_remove(const char *configuration_directory, const char *relative_path, const char *marker_line, GError **error);

/** Sets keys of one group in an INI file, such as a toolkit's settings.ini.
 *
 * Every other line and comment is kept. Works on the user's own file, so
 * no marker is needed; a file that does not parse is left alone.
 *
 * \param configuration_directory the user's configuration directory
 * \param relative_path           the file inside it
 * \param group_name              the group to set the keys in
 * \param keys                    the keys, NULL-terminated
 * \param values                  the values, NULL-terminated, as many as keys
 * \param error                   set when the outcome is MANAGED_FILE_FAILED
 * \return the outcome
 */
enum managed_file_outcome managed_file_set_key_file_values(
    const char        *configuration_directory,
    const char        *relative_path,
    const char        *group_name,
    const char *const *keys,
    const char *const *values,
    GError           **error
);

/** Removes one key of one group in an INI file while it holds a value.
 *
 * The key is removed only while it still holds expected_value, so a value
 * the user chose since is kept. Every other line and comment stays; a file
 * that does not parse is left alone.
 *
 * \param configuration_directory the user's configuration directory
 * \param relative_path           the file inside it
 * \param group_name              the group of the key
 * \param key                     the key to remove
 * \param expected_value          the value the key must still hold
 * \param error                   set when the outcome is MANAGED_FILE_FAILED
 * \return the outcome
 */
enum managed_file_outcome managed_file_remove_key_file_value_if_equal(
    const char *configuration_directory,
    const char *relative_path,
    const char *group_name,
    const char *key,
    const char *expected_value,
    GError    **error
);

#endif
