#ifndef SAVED_DISPLAY_ARRANGEMENTS_H
#define SAVED_DISPLAY_ARRANGEMENTS_H

#include <stdbool.h>

#include <glib.h>

#include "outputs.h"

/** Monitor arrangements people made or locked, one per set of monitors.
 *
 * A set is, for example, the laptop alone, the laptop with the office
 * monitor, or the laptop with the one at home. Monitors are recognised by
 * make, model and serial number, so a locked arrangement comes back
 * whichever port a monitor is plugged into.
 *
 * Kept in an INI file, by default $XDG_STATE_HOME/ds/saved-displays.ini.
 */
struct saved_display_arrangements;

/** Returns the default file path; free it with g_free(). */
char *saved_display_arrangements_default_path(void);

/** Loads the saved arrangements.
 *
 * A missing file is an empty store; a damaged one warns and reads as empty.
 *
 * \param path the INI file to read and later write
 * \return the arrangements, never NULL; free them with saved_display_arrangements_destroy()
 */
struct saved_display_arrangements *saved_display_arrangements_load(const char *path);

/** Frees the arrangements without saving. NULL is ignored. */
void saved_display_arrangements_destroy(struct saved_display_arrangements *arrangements);

/** Tells whether the arrangement of this set of monitors is locked.
 *
 * \param arrangements the saved arrangements
 * \param outputs      the connected monitors
 * \return true when this set of monitors has a locked arrangement
 */
bool saved_display_arrangements_is_locked(
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
);

/** Builds the locked layout of the connected monitors.
 *
 * \param arrangements the saved arrangements
 * \param outputs      the connected monitors
 * \return outputs moved to their locked places, or NULL when this set of
 *         monitors is not locked or the saved places are incomplete; free it
 *         with compositor_output_list_destroy()
 */
struct compositor_output_list *saved_display_arrangements_build_locked_layout(
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
);

/** Builds the remembered layout of the connected monitors, locked or not.
 *
 * \param arrangements the saved arrangements
 * \param outputs      the connected monitors
 * \return outputs moved to their remembered places, or NULL when this set of
 *         monitors has none or the saved places are incomplete; free it with
 *         compositor_output_list_destroy()
 */
struct compositor_output_list *saved_display_arrangements_build_remembered_layout(
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
);

/** Remembers where outputs are, as Windows remembers a display arrangement.
 *
 * A lock stays as it was.
 *
 * \param arrangements the saved arrangements
 * \param outputs      the monitors at their current places
 */
void saved_display_arrangements_remember(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs
);

/** Remembers where outputs are now and locks that arrangement.
 *
 * \param arrangements the saved arrangements
 * \param outputs      the monitors at their current places
 */
void
saved_display_arrangements_lock(struct saved_display_arrangements *arrangements, const struct compositor_output_list *outputs);

/** Keeps the remembered places but stops restoring them.
 *
 * \param arrangements the saved arrangements
 * \param outputs      the monitors whose arrangement is unlocked
 */
void saved_display_arrangements_unlock(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs
);

/** Writes the file at once, readable only by its owner, creating its folder.
 *
 * \param arrangements the saved arrangements
 * \param error        set when writing fails
 * \return false when the file could not be written
 */
bool saved_display_arrangements_save(const struct saved_display_arrangements *arrangements, GError **error);

#endif
