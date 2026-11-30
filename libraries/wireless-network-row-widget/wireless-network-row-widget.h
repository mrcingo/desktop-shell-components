#ifndef WIRELESS_NETWORK_ROW_WIDGET_H
#define WIRELESS_NETWORK_ROW_WIDGET_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "wireless-network-list.h"

/*
 * One Wi-Fi network in a list, as in the network flyout of Windows: its
 * signal, name and state on top; once expanded, what can be done with it:
 * connect (asking for a password where one is needed), disconnect or
 * forget. Updates change only what differs, so a password being typed and
 * the keyboard focus survive them.
 */

struct wireless_network_row_handler {
    /* password is NULL when none was asked for; copy it during the call if needed, it is cleared afterwards. */
    void (*handle_connect)(
        void                          *user_data,
        const struct wireless_network *network,
        const char                    *password,
        bool                           connects_automatically
    );
    void (*handle_disconnect)(void *user_data, const struct wireless_network *network);
    void (*handle_forget)(void *user_data, const struct wireless_network *network);
    /* For networks this form cannot join, such as enterprise ones. */
    void (*handle_open_settings)(void *user_data);
};

struct wireless_network_row;

/* Callbacks must not destroy the row. */
struct wireless_network_row *wireless_network_row_create(
    const struct wireless_network             *network,
    const struct wireless_network_row_handler *handler,
    void                                      *user_data
);

/* Remove the widget from its list first. */
void wireless_network_row_destroy(struct wireless_network_row *row);

/* A GtkListBoxRow. */
GtkWidget *wireless_network_row_get_widget(struct wireless_network_row *row);

const struct wireless_network *wireless_network_row_get_network(const struct wireless_network_row *row);

/* device_is_connecting: the Wi-Fi device is joining the network in use. */
void wireless_network_row_update(
    struct wireless_network_row   *row,
    const struct wireless_network *network,
    bool                           device_is_connecting
);

void wireless_network_row_set_expanded(struct wireless_network_row *row, bool is_expanded);
bool wireless_network_row_is_expanded(const struct wireless_network_row *row);

/* While an attempt for this network is under way the row says "Connecting..." and offers no second one. */
void wireless_network_row_set_waiting(struct wireless_network_row *row, bool is_waiting);

/* A line under the network, such as why connecting failed; "" hides it. */
void wireless_network_row_show_message(struct wireless_network_row *row, const char *message);

/* Expands the row with a password field, as after a wrong password. */
void wireless_network_row_ask_for_password(struct wireless_network_row *row, const char *message);

/* The position in the list, used by the list's sort function. */
void  wireless_network_row_set_position(struct wireless_network_row *row, guint position);
guint wireless_network_row_get_position(const struct wireless_network_row *row);

#endif
