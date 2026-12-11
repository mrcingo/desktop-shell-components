#ifndef NETWORK_PROFILE_ROW_WIDGET_H
#define NETWORK_PROFILE_ROW_WIDGET_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "net-profiles.h"

/** A saved wired or VPN connection in a list.
 *
 * Shows its name and whether it is in use. Activating the row is meant to
 * connect or disconnect it.
 */

struct network_profile_row;

/** Creates a row for profile, which is copied. */
struct network_profile_row *network_profile_row_create(const struct network_connection_profile *profile);

/** Frees row; NULL is ignored.
 *
 * Remove the widget from its list first.
 */
void network_profile_row_destroy(struct network_profile_row *row);

/** Gets the row's widget.
 *
 * \param row the row
 * \return a GtkListBoxRow
 */
GtkWidget *network_profile_row_get_widget(struct network_profile_row *row);

/** The row's own copy of the profile. */
const struct network_connection_profile *network_profile_row_get_profile(const struct network_profile_row *row);

/** Shows profile, which is copied, in the row. */
void network_profile_row_update(struct network_profile_row *row, const struct network_connection_profile *profile);

/** Marks the row as waiting for a request on its connection.
 *
 * While a request for this connection is under way the row says so.
 *
 * \param row        the row
 * \param is_waiting whether a request is under way
 */
void network_profile_row_set_waiting(struct network_profile_row *row, bool is_waiting);

/** Shows a line under the name, such as why connecting failed.
 *
 * \param row     the row
 * \param message the line; "" hides it
 */
void network_profile_row_show_message(struct network_profile_row *row, const char *message);

/** Stores and reads the place the list sorts the row by. */
void  network_profile_row_set_position(struct network_profile_row *row, guint position);
guint network_profile_row_get_position(const struct network_profile_row *row);

#endif
