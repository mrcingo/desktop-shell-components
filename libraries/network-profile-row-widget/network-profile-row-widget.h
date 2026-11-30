#ifndef NETWORK_PROFILE_ROW_WIDGET_H
#define NETWORK_PROFILE_ROW_WIDGET_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "network-manager-connection-profiles.h"

/*
 * A saved wired or VPN connection in a list: its name and whether it is in
 * use. Activating the row is meant to connect or disconnect it.
 */

struct network_profile_row;

struct network_profile_row *network_profile_row_create(const struct network_connection_profile *profile);

/* Remove the widget from its list first. */
void network_profile_row_destroy(struct network_profile_row *row);

/* A GtkListBoxRow. */
GtkWidget *network_profile_row_get_widget(struct network_profile_row *row);

const struct network_connection_profile *network_profile_row_get_profile(const struct network_profile_row *row);

void network_profile_row_update(struct network_profile_row *row, const struct network_connection_profile *profile);

/* While a request for this connection is under way the row says so. */
void network_profile_row_set_waiting(struct network_profile_row *row, bool is_waiting);

/* A line under the name, such as why connecting failed; "" hides it. */
void network_profile_row_show_message(struct network_profile_row *row, const char *message);

void  network_profile_row_set_position(struct network_profile_row *row, guint position);
guint network_profile_row_get_position(const struct network_profile_row *row);

#endif
