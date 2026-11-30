#ifndef NETWORK_MANAGER_CONNECTION_REQUESTS_H
#define NETWORK_MANAGER_CONNECTION_REQUESTS_H

#include <stdbool.h>
#include <stdint.h>

#include <gio/gio.h>

#include "wireless-profile-settings.h"

/*
 * Asks NetworkManager to connect, disconnect, forget a network, scan, and
 * turn Wi-Fi on or off. Every request is asynchronous; NetworkManager
 * checks with polkit whether the user may make it. A connection attempt is
 * followed until it is connected or has failed, and a network joined for
 * the first time is forgotten again when joining fails, as on Windows, so a
 * mistyped password is never kept.
 */

enum network_connection_attempt_outcome {
    NETWORK_CONNECTION_ATTEMPT_CONNECTED,
    NETWORK_CONNECTION_ATTEMPT_NEEDS_PASSWORD, // the password was wrong or is missing
    NETWORK_CONNECTION_ATTEMPT_FAILED,
};

struct network_connection_requests_handler {
    /* An attempt ended; attempt_key is the one it was started with. message is never NULL. */
    void (*handle_attempt_finished)(
        void                                   *user_data,
        const char                             *attempt_key,
        enum network_connection_attempt_outcome outcome,
        const char                             *message
    );
    /* A request other than an attempt was refused, such as forgetting a network. */
    void (*handle_request_failed)(void *user_data, const char *message);
};

struct network_connection_requests;

/* Callbacks may not destroy the requests object. */
struct network_connection_requests *network_connection_requests_create(
    GDBusConnection                                  *connection,
    const struct network_connection_requests_handler *handler,
    void                                             *user_data
);

/* Cancels whatever is under way; no callback follows. */
void network_connection_requests_destroy(struct network_connection_requests *requests);

/*
 * Attempts. A new attempt with the key of one under way replaces it.
 * device_path may be NULL to let NetworkManager choose.
 */
void network_connection_requests_activate_profile(
    struct network_connection_requests *requests,
    const char                         *attempt_key,
    const char                         *profile_path,
    const char                         *device_path
);

void network_connection_requests_join_wireless_network(
    struct network_connection_requests    *requests,
    const char                            *attempt_key,
    const struct wireless_profile_details *details,
    const char                            *device_path,
    const char                            *access_point_path
);

/* Saves a new password into a saved profile, then activates it. */
void network_connection_requests_replace_password(
    struct network_connection_requests *requests,
    const char                         *attempt_key,
    const char                         *profile_path,
    const char                         *password,
    const char                         *device_path
);

/* Whether an attempt with the key is under way. */
bool network_connection_requests_is_attempting(const struct network_connection_requests *requests, const char *attempt_key);

/* Other requests. */
void network_connection_requests_disconnect_device(struct network_connection_requests *requests, const char *device_path);
void network_connection_requests_deactivate(struct network_connection_requests *requests, const char *active_connection_path);
void network_connection_requests_forget_profile(struct network_connection_requests *requests, const char *profile_path);
void network_connection_requests_scan(struct network_connection_requests *requests, const char *device_path);
void network_connection_requests_set_wireless_enabled(struct network_connection_requests *requests, bool is_enabled);

/*
 * How an attempt ended, from the reason its active connection gave
 * (NMActiveConnectionStateReason) and the reason its device last failed
 * with (NMDeviceStateReason, 0 when it did not fail).
 */
enum network_connection_attempt_outcome
network_connection_attempt_outcome_from_reasons(uint32_t connection_reason, uint32_t device_failure_reason);

/* A short sentence for a failed attempt. */
const char *network_connection_attempt_describe_failure(uint32_t connection_reason, uint32_t device_failure_reason);

#endif
