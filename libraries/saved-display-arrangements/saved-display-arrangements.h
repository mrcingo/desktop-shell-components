#ifndef SAVED_DISPLAY_ARRANGEMENTS_H
#define SAVED_DISPLAY_ARRANGEMENTS_H

#include <stdbool.h>

#include <glib.h>

#include "compositor-output-list.h"

/*
 * Monitor arrangements people made or locked, one per set of monitors: the laptop
 * alone, the laptop with the office monitor, the laptop with the one at
 * home. Monitors are recognised by make, model and serial number, so a
 * locked arrangement comes back whichever port a monitor is plugged into.
 *
 * Kept in an INI file, by default
 * $XDG_STATE_HOME/desktop-shell-components/saved-display-arrangements.ini.
 */

struct saved_display_arrangements;

/* Free with g_free(). */
char *saved_display_arrangements_default_path(void);

/* A missing file is an empty store; a damaged one warns and reads as empty. Never returns NULL. */
struct saved_display_arrangements *saved_display_arrangements_load(const char *path);

void saved_display_arrangements_destroy(struct saved_display_arrangements *arrangements);

bool saved_display_arrangements_is_locked(
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
);

/*
 * outputs moved to their locked places, or NULL when this set of monitors
 * is not locked or the saved places are incomplete. Free with
 * compositor_output_list_destroy().
 */
struct compositor_output_list *saved_display_arrangements_build_locked_layout(
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
);

/*
 * outputs moved to their remembered places, locked or not, or NULL when
 * this set of monitors has none or the saved places are incomplete. Free
 * with compositor_output_list_destroy().
 */
struct compositor_output_list *saved_display_arrangements_build_remembered_layout(
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
);

/* Remembers where outputs are, as Windows remembers a display arrangement; a lock stays as it was. */
void saved_display_arrangements_remember(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs
);

/* Remembers where outputs are now and locks that arrangement. */
void
saved_display_arrangements_lock(struct saved_display_arrangements *arrangements, const struct compositor_output_list *outputs);

/* Keeps the remembered places but stops restoring them. */
void saved_display_arrangements_unlock(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs
);

/* Writes the file at once, readable only by its owner, creating its folder. */
bool saved_display_arrangements_save(const struct saved_display_arrangements *arrangements, GError **error);

#endif
