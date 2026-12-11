#ifndef SINGLE_INSTANCE_LOCK_H
#define SINGLE_INSTANCE_LOCK_H

#include <stdbool.h>

/** Makes sure only one copy of a program runs per Wayland display.
 *
 * This lets the compositor start the program on every configuration
 * reload. The lock is an flock(2) on a file in $XDG_RUNTIME_DIR; the kernel
 * releases it when the process exits, even after a crash, so it never goes
 * stale.
 */

struct single_instance_lock;

/** Takes the lock for the current $WAYLAND_DISPLAY.
 *
 * \param instance_name the name the lock is held under
 * \return the lock, or NULL if another copy already holds it or the lock
 *         file cannot be opened; release it with single_instance_lock_release()
 */
struct single_instance_lock *single_instance_lock_acquire(const char *instance_name);

/** Releases and frees lock. NULL is ignored. */
void single_instance_lock_release(struct single_instance_lock *lock);

#endif
