#ifndef REPLACED_EXECUTABLE_RESTART_H
#define REPLACED_EXECUTABLE_RESTART_H

/** Restarts the program from its new file after a package upgrade.
 *
 * After an upgrade the old program keeps running from its deleted file, and
 * copies started on configuration reload leave because it holds the
 * single-instance lock. This restarts the program from its new file, with
 * the same command line, so an upgrade takes effect on the next
 * "swaymsg reload".
 */

struct replaced_executable_restart;

/** Remembers the command line for a later restart.
 *
 * Call before option parsing changes the arguments.
 *
 * \param argument_count the argc of main()
 * \param arguments      the argv of main(); copied
 * \return the restart; free with replaced_executable_restart_destroy()
 */
struct replaced_executable_restart *replaced_executable_restart_create(int argument_count, char *arguments[]);

/** Frees restart. NULL is ignored. */
void replaced_executable_restart_destroy(struct replaced_executable_restart *restart);

/** Restarts from the new file if the running file was replaced.
 *
 * Replaces this process with the new file; file descriptors opened with
 * O_CLOEXEC, such as the instance lock, close. Returns only when nothing
 * was replaced or the new file cannot run.
 *
 * \param restart the remembered command line
 */
void replaced_executable_restart_if_replaced(const struct replaced_executable_restart *restart);

/** Finds the installed path of a replaced file; for tests.
 *
 * \param link_target the target of the /proc/self/exe link
 * \return the installed path when link_target names a deleted file, else NULL;
 *         free with g_free()
 */
char *replaced_executable_find_new_path(const char *link_target);

#endif
