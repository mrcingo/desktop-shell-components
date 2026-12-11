#ifndef NETWORK_MANAGER_CONNECTION_REQUESTS_H
#define NETWORK_MANAGER_CONNECTION_REQUESTS_H

#include <stdbool.h>
#include <stdint.h>

#include <gio/gio.h>

#include "wifi-profile.h"

/** Asks NetworkManager to change the network.
 *
 * Connect, disconnect, forget a network, scan, and turn Wi-Fi on or off.
 * Every request is asynchronous; NetworkManager checks with polkit whether
 * the user may make it. A connection attempt is followed until it is
 * connected or has failed, and a network joined for the first time is
 * forgotten again when joining fails, as on Windows, so a mistyped password
 * is never kept.
 */

enum network_connection_attempt_outcome {
    NETWORK_CONNECTION_ATTEMPT_CONNECTED,
    NETWORK_CONNECTION_ATTEMPT_NEEDS_PASSWORD, // the password was wrong or is missing
    NETWORK_CONNECTION_ATTEMPT_FAILED,
};

struct network_connection_requests_handler {
    /** An attempt ended.
     *
     * attempt_key is the one it was started with. message is never NULL.
     */
    void (*handle_attempt_finished)(
        void                                   *user_data,
        const char                             *attempt_key,
        enum network_connection_attempt_outcome outcome,
        const char                             *message
    );
    /** A request other than an attempt was refused, such as forgetting a network. */
    void (*handle_request_failed)(void *user_data, const char *message);
};

struct network_connection_requests;

/** Creates the requests object.
 *
 * \param connection the system bus; the object keeps a reference
 * \param handler    the callbacks, which may not destroy the requests object;
 *                   not copied, must outlive it
 * \param user_data  passed to every callback
 * \return the requests object; free it with network_connection_requests_destroy()
 */
struct network_connection_requests *network_connection_requests_create(
    GDBusConnection                                  *connection,
    const struct network_connection_requests_handler *handler,
    void                                             *user_data
);

/** Frees requests and cancels whatever is under way; no callback follows. NULL is ignored. */
void network_connection_requests_destroy(struct network_connection_requests *requests);

/** Attempts to connect a saved profile.
 *
 * A new attempt with the key of one under way replaces it.
 *
 * \param requests     the requests object
 * \param attempt_key  the key the outcome is reported with
 * \param profile_path the profile's settings path
 * \param device_path  the device to use, or NULL to let NetworkManager choose
 */
void network_connection_requests_activate_profile(
    struct network_connection_requests *requests,
    const char                         *attempt_key,
    const char                         *profile_path,
    const char                         *device_path
);

/** Attempts to join a Wi-Fi network with a new saved profile.
 *
 * A new attempt with the key of one under way replaces it.
 *
 * \param requests          the requests object
 * \param attempt_key       the key the outcome is reported with
 * \param details           the network and how to join it
 * \param device_path       the device to use, or NULL to let NetworkManager choose
 * \param access_point_path the access point to join, or NULL
 */
void network_connection_requests_join_wireless_network(
    struct network_connection_requests    *requests,
    const char                            *attempt_key,
    const struct wireless_profile_details *details,
    const char                            *device_path,
    const char                            *access_point_path
);

/** Saves a new password into a saved profile, then activates it.
 *
 * A new attempt with the key of one under way replaces it.
 *
 * \param requests     the requests object
 * \param attempt_key  the key the outcome is reported with
 * \param profile_path the profile's settings path
 * \param password     the new password
 * \param device_path  the device to use, or NULL to let NetworkManager choose
 */
void network_connection_requests_replace_password(
    struct network_connection_requests *requests,
    const char                         *attempt_key,
    const char                         *profile_path,
    const char                         *password,
    const char                         *device_path
);

/** Returns whether an attempt with the key is under way. */
bool network_connection_requests_is_attempting(const struct network_connection_requests *requests, const char *attempt_key);

/** Disconnects the device at device_path. */
void network_connection_requests_disconnect_device(struct network_connection_requests *requests, const char *device_path);
/** Deactivates the active connection at active_connection_path. */
void network_connection_requests_deactivate(struct network_connection_requests *requests, const char *active_connection_path);
/** Deletes the saved profile at profile_path. */
void network_connection_requests_forget_profile(struct network_connection_requests *requests, const char *profile_path);
/** Asks the Wi-Fi device at device_path to scan. */
void network_connection_requests_scan(struct network_connection_requests *requests, const char *device_path);
/** Turns Wi-Fi on or off. */
void network_connection_requests_set_wireless_enabled(struct network_connection_requests *requests, bool is_enabled);

/** Tells how an attempt ended.
 *
 * \param connection_reason     the reason its active connection gave
 *                              (NMActiveConnectionStateReason)
 * \param device_failure_reason the reason its device last failed with
 *                              (NMDeviceStateReason), 0 when it did not fail
 * \return the outcome
 */
enum network_connection_attempt_outcome
network_connection_attempt_outcome_from_reasons(uint32_t connection_reason, uint32_t device_failure_reason);

/** Describes a failed attempt in a short sentence.
 *
 * \param connection_reason     as for network_connection_attempt_outcome_from_reasons()
 * \param device_failure_reason as for network_connection_attempt_outcome_from_reasons()
 * \return the sentence
 */
const char *network_connection_attempt_describe_failure(uint32_t connection_reason, uint32_t device_failure_reason);

#endif
