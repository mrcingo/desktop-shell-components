#ifndef NOTIFICATION_STORE_H
#define NOTIFICATION_STORE_H

#include <stdbool.h>
#include <stdint.h>

#include <glib.h>

#include "notify-request.h"

/** The recent notifications, newest first, at most a given number.
 *
 * A new notification replaces an older one with the ID it names, or with
 * the same replacement tag, and keeps that ID; otherwise it gets the next
 * ID, never 0. Transient notifications never count as unread.
 */

struct notification_store;

/** Creates an empty store that keeps at most maximum_count notifications, and at least 1. */
struct notification_store *notification_store_create(guint maximum_count);

/** Frees store and releases its notifications. NULL is ignored. */
void notification_store_destroy(struct notification_store *store);

/** Stores a notification and sets its ID.
 *
 * The notification it replaced, or the oldest ones dropped to stay within
 * the maximum, are added to removed so their timers can stop.
 *
 * \param store        the store
 * \param notification the notification; the store takes a reference
 * \param replaces_id  the ID of the notification to replace, as Notify gives it
 * \param removed      receives the replaced and dropped notifications, as references
 *                     the caller releases
 */
void notification_store_add(
    struct notification_store   *store,
    struct notification_request *notification,
    uint32_t                     replaces_id,
    GPtrArray                   *removed
);

/** Finds a notification by ID.
 *
 * \param store the store
 * \param id    the notification's ID
 * \return the notification, or NULL when no notification has the ID
 */
struct notification_request *notification_store_find(struct notification_store *store, uint32_t id);

/** Removes a notification by ID.
 *
 * \param store the store
 * \param id    the notification's ID
 * \return the notification, a reference the caller releases, or NULL
 */
struct notification_request *notification_store_take(struct notification_store *store, uint32_t id);

/** Counts the unread notifications. */
guint notification_store_count_unread(struct notification_store *store);

/** Finds the newest unread notification.
 *
 * \param store the store
 * \return the notification, or NULL
 */
struct notification_request *notification_store_find_latest_unread(struct notification_store *store);

/** Marks every notification read.
 *
 * \param store      the store
 * \param newly_read receives every notification that was unread, as references the caller releases
 */
void notification_store_mark_all_read(struct notification_store *store, GPtrArray *newly_read);

/** Lists the unread notifications.
 *
 * \param store  the store
 * \param unread receives every unread notification, newest first, as references the caller releases
 */
void notification_store_list_unread(struct notification_store *store, GPtrArray *unread);

#endif
