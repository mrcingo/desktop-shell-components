#ifndef NETWORK_CONNECTION_CHOOSER_WIDGET_H
#define NETWORK_CONNECTION_CHOOSER_WIDGET_H

#include <stdbool.h>

#include <gtk/gtk.h>

#include "net-overview.h"
#include "net-requests.h"

/** The panel for choosing a network, like the Wi-Fi flyout of Windows 11.
 *
 * Wi-Fi on or off, the networks in reach (activate one to open it and
 * connect, disconnect or forget), saved wired and VPN connections, a scan
 * button and a way to the full settings. It shows what it is given and
 * reports what the person asks for; it never talks to a service itself.
 */

struct network_connection_chooser_handler {
    /** Wi-Fi was switched on or off. */
    void (*handle_wireless_switched)(void *user_data, bool is_enabled);
    /** Connecting to a network was asked for.
     *
     * password is NULL when none was asked for; copy it during the call if
     * needed.
     */
    void (*handle_wireless_connect)(
        void                          *user_data,
        const struct wireless_network *network,
        const char                    *password,
        bool                           connects_automatically
    );
    /** Disconnecting from a network was asked for. */
    void (*handle_wireless_disconnect)(void *user_data, const struct wireless_network *network);
    /** Forgetting a network was asked for. */
    void (*handle_wireless_forget)(void *user_data, const struct wireless_network *network);
    /** A wired or VPN connection was activated: connect it, or disconnect it when in use. */
    void (*handle_profile_toggle)(void *user_data, const struct network_connection_profile *profile);
    /** The scan button was pressed. */
    void (*handle_scan)(void *user_data);
    /** The way to the full settings was chosen. */
    void (*handle_open_settings)(void *user_data);
};

struct network_connection_chooser;

/** Creates the chooser.
 *
 * \param width     the panel's width in pixels
 * \param handler   the callbacks, which must not destroy the chooser; not
 *                  copied, must outlive the chooser
 * \param user_data passed to every callback
 * \return the chooser; free it with network_connection_chooser_destroy()
 */
struct network_connection_chooser *
network_connection_chooser_create(int width, const struct network_connection_chooser_handler *handler, void *user_data);

/** Frees chooser. NULL is ignored. */
void network_connection_chooser_destroy(struct network_connection_chooser *chooser);

/** Returns the chooser's panel widget. */
GtkWidget *network_connection_chooser_get_widget(struct network_connection_chooser *chooser);

/** Shows a new reading.
 *
 * Rows are updated in place, so an open row and its typed password stay.
 *
 * \param chooser  the chooser
 * \param overview the reading to show
 */
void network_connection_chooser_show_overview(
    struct network_connection_chooser        *chooser,
    const struct network_connection_overview *overview
);

/** Returns the key an attempt for a network is reported with.
 *
 * \param network the network
 * \return the network name in hexadecimal; free it with g_free()
 */
char *network_connection_chooser_wireless_attempt_key(const struct wireless_network *network);
/** Returns the key an attempt for a saved connection is reported with.
 *
 * \param profile the saved connection
 * \return the connection's settings path; free it with g_free()
 */
char *network_connection_chooser_profile_attempt_key(const struct network_connection_profile *profile);

/** Shows how an attempt ended on the row it was started from.
 *
 * \param chooser     the chooser
 * \param attempt_key the key from ..._wireless_attempt_key() or ..._profile_attempt_key()
 * \param outcome     how the attempt ended
 * \param message     a description of the outcome
 */
void network_connection_chooser_report_attempt(
    struct network_connection_chooser      *chooser,
    const char                             *attempt_key,
    enum network_connection_attempt_outcome outcome,
    const char                             *message
);

/** Shows a line at the bottom, such as a refused request; "" hides it. */
void network_connection_chooser_report_problem(struct network_connection_chooser *chooser, const char *message);

/** Gives the keyboard to the list, so arrow keys and Enter work at once. */
void network_connection_chooser_focus(struct network_connection_chooser *chooser);

#endif
