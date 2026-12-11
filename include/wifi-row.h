#ifndef WIRELESS_NETWORK_ROW_WIDGET_H
#define WIRELESS_NETWORK_ROW_WIDGET_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "wifi-list.h"

/** One Wi-Fi network in a list, as in the network flyout of Windows.
 *
 * Its signal, name and state on top; once expanded, what can be done with
 * it: connect (asking for a password where one is needed), disconnect or
 * forget. Updates change only what differs, so a password being typed and
 * the keyboard focus survive them.
 */

struct wireless_network_row_handler {
    /** Connect was chosen.
     *
     * password is NULL when none was asked for; copy it during the call if
     * needed, it is cleared afterwards.
     */
    void (*handle_connect)(
        void                          *user_data,
        const struct wireless_network *network,
        const char                    *password,
        bool                           connects_automatically
    );
    /** Disconnect was chosen. */
    void (*handle_disconnect)(void *user_data, const struct wireless_network *network);
    /** Forget was chosen. */
    void (*handle_forget)(void *user_data, const struct wireless_network *network);
    /** The settings were asked for, for networks this form cannot join, such as enterprise ones. */
    void (*handle_open_settings)(void *user_data);
};

struct wireless_network_row;

/** Creates a row, collapsed.
 *
 * \param network   the network; copied
 * \param handler   the callbacks, which must not destroy the row; not copied, must outlive the row
 * \param user_data passed to every callback
 * \return the row; free it with wireless_network_row_destroy()
 */
struct wireless_network_row *wireless_network_row_create(
    const struct wireless_network             *network,
    const struct wireless_network_row_handler *handler,
    void                                      *user_data
);

/** Frees row. NULL is ignored. Remove the widget from its list first. */
void wireless_network_row_destroy(struct wireless_network_row *row);

/** Returns the row's widget, a GtkListBoxRow. */
GtkWidget *wireless_network_row_get_widget(struct wireless_network_row *row);

/** Returns the network the row shows, owned by the row. */
const struct wireless_network *wireless_network_row_get_network(const struct wireless_network_row *row);

/** Shows a newer reading of the network.
 *
 * \param row                  the row
 * \param network              the network; copied
 * \param device_is_connecting the Wi-Fi device is joining the network in use
 */
void wireless_network_row_update(
    struct wireless_network_row   *row,
    const struct wireless_network *network,
    bool                           device_is_connecting
);

/** Expands or collapses the row. */
void wireless_network_row_set_expanded(struct wireless_network_row *row, bool is_expanded);
/** Returns whether the row is expanded. */
bool wireless_network_row_is_expanded(const struct wireless_network_row *row);

/** Marks an attempt for this network as under way or over.
 *
 * While one is under way the row says "Connecting..." and offers no second one.
 */
void wireless_network_row_set_waiting(struct wireless_network_row *row, bool is_waiting);

/** Shows a line under the network, such as why connecting failed; "" hides it. */
void wireless_network_row_show_message(struct wireless_network_row *row, const char *message);

/** Expands the row with a password field, as after a wrong password.
 *
 * \param row     the row
 * \param message the line shown under the network
 */
void wireless_network_row_ask_for_password(struct wireless_network_row *row, const char *message);

/** Sets and gets the position in the list, used by the list's sort function. */
void  wireless_network_row_set_position(struct wireless_network_row *row, guint position);
guint wireless_network_row_get_position(const struct wireless_network_row *row);

#endif
