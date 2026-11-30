#define _DEFAULT_SOURCE // explicit_bzero(), provided by glibc and musl

#include <string.h>

#include "network-manager-connection-requests.h"
#include "system-bus-properties.h"

static const char service_name[]                = "org.freedesktop.NetworkManager";
static const char manager_path[]                = "/org/freedesktop/NetworkManager";
static const char profile_interface[]           = "org.freedesktop.NetworkManager.Settings.Connection";
static const char device_interface[]            = "org.freedesktop.NetworkManager.Device";
static const char wireless_interface[]          = "org.freedesktop.NetworkManager.Device.Wireless";
static const char active_connection_interface[] = "org.freedesktop.NetworkManager.Connection.Active";

/* NMActiveConnectionState, NMActiveConnectionStateReason, NMDeviceState and NMDeviceStateReason values. */
enum {
    CONNECTION_ACTIVATED         = 2,
    CONNECTION_DEACTIVATED       = 4,
    CONNECTION_REASON_NO_SECRETS = 9,
    DEVICE_FAILED                = 120,
    DEVICE_REASON_NO_SECRETS     = 7,
    UNKNOWN_REASON               = 0,
};

/* A polkit question may be on screen while a request waits. */
static const int request_timeout_milliseconds = 60 * 1000;

static const char password_failure_message[] = "The password is wrong";
static const char generic_failure_message[]  = "Cannot connect to this network";

struct network_connection_requests {
    GDBusConnection                                  *connection;
    GCancellable                                     *cancellable; // for requests other than attempts
    GPtrArray                                        *attempts;    // struct connection_attempt
    const struct network_connection_requests_handler *handler;
    void                                             *user_data;
};

struct connection_attempt {
    struct network_connection_requests *requests;
    char                               *attempt_key;
    char                               *device_path;            // NULL lets NetworkManager choose
    char                               *profile_path;           // the profile whose password is being replaced
    char                               *password;               // wiped once sent
    char                               *added_profile_path;     // forgotten again when the attempt fails
    char                               *active_connection_path; // NULL until NetworkManager has started
    GCancellable                       *cancellable;
    guint                               connection_subscription;
    guint                               device_subscription;
    uint32_t                            device_failure_reason;
};

/* ---- outcomes */

static const struct {
    uint32_t    reason;
    const char *message;
} device_failure_messages[] = {
    {5,  "The network gave no address"},
    {11, "The network did not answer" },
    {53, "The network is out of reach"},
};

static const struct {
    uint32_t    reason;
    const char *message;
} connection_failure_messages[] = {
    {2,  "Stopped"                      },
    {5,  "The network gave no address"  },
    {6,  "The network did not answer"   },
    {7,  "The VPN service did not start"},
    {8,  "The VPN service did not start"},
    {10, "Login failed"                 },
    {14, "The device was removed"       },
};

enum network_connection_attempt_outcome
network_connection_attempt_outcome_from_reasons(
    uint32_t connection_reason,
    uint32_t device_failure_reason
)
{
    if (connection_reason == CONNECTION_REASON_NO_SECRETS) {
        return NETWORK_CONNECTION_ATTEMPT_NEEDS_PASSWORD;
    }

    if (device_failure_reason == DEVICE_REASON_NO_SECRETS) {
        return NETWORK_CONNECTION_ATTEMPT_NEEDS_PASSWORD;
    }

    return NETWORK_CONNECTION_ATTEMPT_FAILED;
}

static const char *
find_device_failure_message(
    uint32_t device_failure_reason
)
{
    for (size_t i = 0; i < G_N_ELEMENTS(device_failure_messages); i++) {
        if (device_failure_messages[i].reason == device_failure_reason) {
            return device_failure_messages[i].message;
        }
    }

    return NULL;
}

static const char *
find_connection_failure_message(
    uint32_t connection_reason
)
{
    for (size_t i = 0; i < G_N_ELEMENTS(connection_failure_messages); i++) {
        if (connection_failure_messages[i].reason == connection_reason) {
            return connection_failure_messages[i].message;
        }
    }

    return generic_failure_message;
}

/* The device knows best why a connection failed; the active connection often only says "device disconnected". */
const char *
network_connection_attempt_describe_failure(
    uint32_t connection_reason,
    uint32_t device_failure_reason
)
{
    const char *device_message = find_device_failure_message(device_failure_reason);

    if (network_connection_attempt_outcome_from_reasons(connection_reason, device_failure_reason) ==
        NETWORK_CONNECTION_ATTEMPT_NEEDS_PASSWORD) {
        return password_failure_message;
    }

    if (device_message != NULL) {
        return device_message;
    }

    return find_connection_failure_message(connection_reason);
}

/* ---- calls */

static void
call_network_manager(
    struct network_connection_requests *requests,
    const char                         *object_path,
    const char                         *interface_name,
    const char                         *method_name,
    GVariant                           *parameters,
    const GVariantType                 *reply_type,
    GCancellable                       *cancellable,
    GAsyncReadyCallback                 callback,
    void                               *user_data
)
{
    g_dbus_connection_call(
        requests->connection,
        service_name,
        object_path,
        interface_name,
        method_name,
        parameters,
        reply_type,
        G_DBUS_CALL_FLAGS_NONE,
        request_timeout_milliseconds,
        cancellable,
        callback,
        user_data
    );
}

/* A cancelled call's user data may be gone already. */
static bool
was_cancelled(
    const GError *error
)
{
    return g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED);
}

/* The message without the D-Bus error name in front of it. */
static GVariant *
finish_call(
    GObject      *connection,
    GAsyncResult *result,
    GError      **error
)
{
    GVariant *reply = g_dbus_connection_call_finish(G_DBUS_CONNECTION(connection), result, error);

    if (reply == NULL) {
        g_dbus_error_strip_remote_error(*error);
    }

    return reply;
}

static const char *
object_path_or_none(
    const char *object_path
)
{
    if (object_path == NULL) {
        return "/";
    }

    return object_path;
}

/* ---- requests other than attempts */

static void
report_request_failure(
    struct network_connection_requests *requests,
    const GError                       *error
)
{
    requests->handler->handle_request_failed(requests->user_data, error->message);
}

static void
handle_request_reply(
    GObject      *connection,
    GAsyncResult *result,
    void         *user_data
)
{
    g_autoptr(GError)   error = NULL;
    g_autoptr(GVariant) reply = finish_call(connection, result, &error);

    if (reply != NULL) {
        return;
    }

    if (!was_cancelled(error)) {
        report_request_failure(user_data, error);
    }
}

static void
send_request(
    struct network_connection_requests *requests,
    const char                         *object_path,
    const char                         *interface_name,
    const char                         *method_name,
    GVariant                           *parameters
)
{
    call_network_manager(
        requests,
        object_path,
        interface_name,
        method_name,
        parameters,
        NULL,
        requests->cancellable,
        handle_request_reply,
        requests
    );
}

void
network_connection_requests_disconnect_device(
    struct network_connection_requests *requests,
    const char                         *device_path
)
{
    send_request(requests, device_path, device_interface, "Disconnect", NULL);
}

void
network_connection_requests_deactivate(
    struct network_connection_requests *requests,
    const char                         *active_connection_path
)
{
    send_request(requests, manager_path, service_name, "DeactivateConnection", g_variant_new("(o)", active_connection_path));
}

void
network_connection_requests_forget_profile(
    struct network_connection_requests *requests,
    const char                         *profile_path
)
{
    send_request(requests, profile_path, profile_interface, "Delete", NULL);
}

/* NetworkManager refuses scans that come too often; the next scan simply brings the news. */
static void
handle_scan_reply(
    GObject      *connection,
    GAsyncResult *result,
    void         *user_data
)
{
    g_autoptr(GError)   error = NULL;
    g_autoptr(GVariant) reply = finish_call(connection, result, &error);

    if (reply == NULL) {
        g_debug("no scan now: %s", error->message);
    }
}

void
network_connection_requests_scan(
    struct network_connection_requests *requests,
    const char                         *device_path
)
{
    call_network_manager(
        requests,
        device_path,
        wireless_interface,
        "RequestScan",
        g_variant_new("(a{sv})", NULL),
        NULL,
        requests->cancellable,
        handle_scan_reply,
        NULL
    );
}

void
network_connection_requests_set_wireless_enabled(
    struct network_connection_requests *requests,
    bool                                is_enabled
)
{
    system_bus_property_write(
        requests->connection,
        service_name,
        manager_path,
        service_name,
        "WirelessEnabled",
        g_variant_new_boolean(is_enabled)
    );
}

/* ---- attempts */

static void
wipe_password(
    struct connection_attempt *attempt
)
{
    if (attempt->password == NULL) {
        return;
    }

    explicit_bzero(attempt->password, strlen(attempt->password));
    g_clear_pointer(&attempt->password, g_free);
}

static void
stop_following(
    struct connection_attempt *attempt
)
{
    GDBusConnection *connection = attempt->requests->connection;

    if (attempt->connection_subscription != 0) {
        g_dbus_connection_signal_unsubscribe(connection, attempt->connection_subscription);
    }

    if (attempt->device_subscription != 0) {
        g_dbus_connection_signal_unsubscribe(connection, attempt->device_subscription);
    }
}

static void
stop_attempt(
    struct connection_attempt *attempt
)
{
    g_cancellable_cancel(attempt->cancellable);
    g_object_unref(attempt->cancellable);
    stop_following(attempt);
    wipe_password(attempt);
}

static void
free_attempt(
    struct connection_attempt *attempt
)
{
    stop_attempt(attempt);
    g_free(attempt->attempt_key);
    g_free(attempt->device_path);
    g_free(attempt->profile_path);
    g_free(attempt->added_profile_path);
    g_free(attempt->active_connection_path);
    g_free(attempt);
}

static struct connection_attempt *
find_attempt(
    const struct network_connection_requests *requests,
    const char                               *attempt_key
)
{
    for (guint i = 0; i < requests->attempts->len; i++) {
        struct connection_attempt *attempt = g_ptr_array_index(requests->attempts, i);

        if (strcmp(attempt->attempt_key, attempt_key) == 0) {
            return attempt;
        }
    }

    return NULL;
}

bool
network_connection_requests_is_attempting(
    const struct network_connection_requests *requests,
    const char                               *attempt_key
)
{
    return find_attempt(requests, attempt_key) != NULL;
}

/* Its calls are cancelled and its signals no longer followed. */
static void
remove_attempt(
    struct network_connection_requests *requests,
    const char                         *attempt_key
)
{
    struct connection_attempt *attempt = find_attempt(requests, attempt_key);

    if (attempt != NULL) {
        g_ptr_array_remove(requests->attempts, attempt);
    }
}

static struct connection_attempt *
start_attempt(
    struct network_connection_requests *requests,
    const char                         *attempt_key,
    const char                         *device_path
)
{
    struct connection_attempt *attempt = g_new0(struct connection_attempt, 1);

    remove_attempt(requests, attempt_key);

    *attempt = (struct connection_attempt){
        .requests    = requests,
        .attempt_key = g_strdup(attempt_key),
        .device_path = g_strdup(device_path),
        .cancellable = g_cancellable_new(),
    };

    g_ptr_array_add(requests->attempts, attempt);

    return attempt;
}

/* The attempt is freed before the handler hears of it, so the handler may start another with the same key. */
static void
finish_attempt(
    struct connection_attempt              *attempt,
    enum network_connection_attempt_outcome outcome,
    const char                             *message
)
{
    struct network_connection_requests *requests = attempt->requests;

    g_autofree char *attempt_key  = g_strdup(attempt->attempt_key);
    g_autofree char *kept_message = g_strdup(message);

    g_ptr_array_remove(requests->attempts, attempt);
    requests->handler->handle_attempt_finished(requests->user_data, attempt_key, outcome, kept_message);
}

/* A network joined for the first time is not kept when joining fails. */
static void
forget_added_profile(
    struct connection_attempt *attempt
)
{
    if (attempt->added_profile_path == NULL) {
        return;
    }

    network_connection_requests_forget_profile(attempt->requests, attempt->added_profile_path);
}

static void
fail_attempt(
    struct connection_attempt *attempt,
    uint32_t                   connection_reason
)
{
    uint32_t device_reason = attempt->device_failure_reason;

    forget_added_profile(attempt);
    finish_attempt(
        attempt,
        network_connection_attempt_outcome_from_reasons(connection_reason, device_reason),
        network_connection_attempt_describe_failure(connection_reason, device_reason)
    );
}

static void
fail_attempt_with_error(
    struct connection_attempt *attempt,
    const GError              *error
)
{
    forget_added_profile(attempt);
    finish_attempt(attempt, NETWORK_CONNECTION_ATTEMPT_FAILED, error->message);
}

static void
handle_connection_state(
    struct connection_attempt *attempt,
    uint32_t                   state,
    uint32_t                   reason
)
{
    if (state == CONNECTION_ACTIVATED) {
        finish_attempt(attempt, NETWORK_CONNECTION_ATTEMPT_CONNECTED, "Connected");
        return;
    }

    if (state == CONNECTION_DEACTIVATED) {
        fail_attempt(attempt, reason);
    }
}

static void
handle_connection_state_signal(
    GDBusConnection *connection,
    const char      *sender_name,
    const char      *object_path,
    const char      *interface_name,
    const char      *signal_name,
    GVariant        *parameters,
    void            *user_data
)
{
    uint32_t state  = 0;
    uint32_t reason = 0;

    if (!g_variant_is_of_type(parameters, G_VARIANT_TYPE("(uu)"))) {
        return;
    }

    g_variant_get(parameters, "(uu)", &state, &reason);
    handle_connection_state(user_data, state, reason);
}

/* Whether a device's StateChanged (new state, old state, reason) says it failed, and why. */
static bool
read_device_failure(
    GVariant *parameters,
    uint32_t *reason
)
{
    uint32_t new_state = 0;
    uint32_t old_state = 0;

    if (!g_variant_is_of_type(parameters, G_VARIANT_TYPE("(uuu)"))) {
        return false;
    }

    g_variant_get(parameters, "(uuu)", &new_state, &old_state, reason);

    return new_state == DEVICE_FAILED;
}

/* Remembered for the active connection's end, which often gives a vaguer reason. */
static void
handle_device_state_signal(
    GDBusConnection *connection,
    const char      *sender_name,
    const char      *object_path,
    const char      *interface_name,
    const char      *signal_name,
    GVariant        *parameters,
    void            *user_data
)
{
    struct connection_attempt *attempt = user_data;
    uint32_t                   reason  = 0;

    if (read_device_failure(parameters, &reason)) {
        attempt->device_failure_reason = reason;
    }
}

static guint
subscribe_to_state_changes(
    struct connection_attempt *attempt,
    const char                *object_path,
    const char                *interface_name,
    GDBusSignalCallback        callback
)
{
    return g_dbus_connection_signal_subscribe(
        attempt->requests->connection,
        service_name,
        interface_name,
        "StateChanged",
        object_path,
        NULL,
        G_DBUS_SIGNAL_FLAGS_NONE,
        callback,
        attempt,
        NULL
    );
}

static void
subscribe_to_device(
    struct connection_attempt *attempt
)
{
    if (attempt->device_path == NULL) {
        return;
    }

    attempt->device_subscription = subscribe_to_state_changes(
        attempt,
        attempt->device_path,
        device_interface,
        handle_device_state_signal
    );
}

/* The state may have changed before the subscription; it is read once after it. A vanished connection has ended. */
static void
read_connection_state(
    struct connection_attempt *attempt
)
{
    g_autoptr(GVariant) properties = system_bus_properties_read_all(
        attempt->requests->connection,
        service_name,
        attempt->active_connection_path,
        active_connection_interface
    );

    uint32_t state = CONNECTION_DEACTIVATED;

    system_bus_dictionary_lookup_unsigned(properties, "State", &state);
    handle_connection_state(attempt, state, UNKNOWN_REASON);
}

static void
follow_active_connection(
    struct connection_attempt *attempt,
    const char                *active_connection_path
)
{
    attempt->active_connection_path  = g_strdup(active_connection_path);
    attempt->connection_subscription = subscribe_to_state_changes(
        attempt,
        active_connection_path,
        active_connection_interface,
        handle_connection_state_signal
    );

    subscribe_to_device(attempt);
    read_connection_state(attempt);
}

/* The reply, or NULL once a failure has ended the attempt; a cancelled attempt is gone and stays untouched. */
static GVariant *
finish_attempt_call(
    GObject      *connection,
    GAsyncResult *result,
    void         *user_data
)
{
    g_autoptr(GError) error = NULL;

    GVariant *reply = finish_call(connection, result, &error);

    if (reply != NULL) {
        return reply;
    }

    if (!was_cancelled(error)) {
        fail_attempt_with_error(user_data, error);
    }

    return NULL;
}

/* ActivateConnection answers (o): the active connection. */
static void
handle_activation_reply(
    GObject      *connection,
    GAsyncResult *result,
    void         *user_data
)
{
    g_autoptr(GVariant) reply = finish_attempt_call(connection, result, user_data);

    const char *active_connection_path = NULL;

    if (reply == NULL) {
        return;
    }

    g_variant_get(reply, "(&o)", &active_connection_path);
    follow_active_connection(user_data, active_connection_path);
}

static void
activate_attempt_profile(
    struct connection_attempt *attempt,
    const char                *profile_path
)
{
    call_network_manager(
        attempt->requests,
        manager_path,
        service_name,
        "ActivateConnection",
        g_variant_new("(ooo)", profile_path, object_path_or_none(attempt->device_path), "/"),
        G_VARIANT_TYPE("(o)"),
        attempt->cancellable,
        handle_activation_reply,
        attempt
    );
}

void
network_connection_requests_activate_profile(
    struct network_connection_requests *requests,
    const char                         *attempt_key,
    const char                         *profile_path,
    const char                         *device_path
)
{
    struct connection_attempt *attempt = start_attempt(requests, attempt_key, device_path);

    activate_attempt_profile(attempt, profile_path);
}

static void
follow_joined_network(
    struct connection_attempt *attempt,
    const char                *added_profile_path,
    const char                *active_connection_path
)
{
    attempt->added_profile_path = g_strdup(added_profile_path);

    follow_active_connection(attempt, active_connection_path);
}

/* AddAndActivateConnection answers (oo): the new profile and the active connection. */
static void
handle_join_reply(
    GObject      *connection,
    GAsyncResult *result,
    void         *user_data
)
{
    g_autoptr(GVariant) reply = finish_attempt_call(connection, result, user_data);

    const char *profile_path           = NULL;
    const char *active_connection_path = NULL;

    if (reply == NULL) {
        return;
    }

    g_variant_get(reply, "(&o&o)", &profile_path, &active_connection_path);
    follow_joined_network(user_data, profile_path, active_connection_path);
}

void
network_connection_requests_join_wireless_network(
    struct network_connection_requests    *requests,
    const char                            *attempt_key,
    const struct wireless_profile_details *details,
    const char                            *device_path,
    const char                            *access_point_path
)
{
    struct connection_attempt *attempt  = start_attempt(requests, attempt_key, device_path);
    GVariant                  *settings = wireless_profile_settings_build(details);

    call_network_manager(
        requests,
        manager_path,
        service_name,
        "AddAndActivateConnection",
        g_variant_new("(@a{sa{sv}}oo)", settings, object_path_or_none(device_path), object_path_or_none(access_point_path)),
        G_VARIANT_TYPE("(oo)"),
        attempt->cancellable,
        handle_join_reply,
        attempt
    );
}

static void
handle_update_reply(
    GObject      *connection,
    GAsyncResult *result,
    void         *user_data
)
{
    g_autoptr(GVariant) reply = finish_attempt_call(connection, result, user_data);

    struct connection_attempt *attempt = user_data;

    if (reply == NULL) {
        return;
    }

    activate_attempt_profile(attempt, attempt->profile_path);
}

static void
save_replaced_password(
    struct connection_attempt *attempt,
    GVariant                  *saved_settings
)
{
    GVariant *settings = wireless_profile_settings_replace_password(saved_settings, attempt->password);

    wipe_password(attempt);
    call_network_manager(
        attempt->requests,
        attempt->profile_path,
        profile_interface,
        "Update",
        g_variant_new("(@a{sa{sv}})", settings),
        NULL,
        attempt->cancellable,
        handle_update_reply,
        attempt
    );
}

static void
handle_saved_settings_reply(
    GObject      *connection,
    GAsyncResult *result,
    void         *user_data
)
{
    g_autoptr(GVariant) reply          = finish_attempt_call(connection, result, user_data);
    g_autoptr(GVariant) saved_settings = NULL;

    if (reply == NULL) {
        return;
    }

    saved_settings = g_variant_get_child_value(reply, 0);

    save_replaced_password(user_data, saved_settings);
}

void
network_connection_requests_replace_password(
    struct network_connection_requests *requests,
    const char                         *attempt_key,
    const char                         *profile_path,
    const char                         *password,
    const char                         *device_path
)
{
    struct connection_attempt *attempt = start_attempt(requests, attempt_key, device_path);

    attempt->profile_path = g_strdup(profile_path);
    attempt->password     = g_strdup(password);

    call_network_manager(
        requests,
        profile_path,
        profile_interface,
        "GetSettings",
        NULL,
        G_VARIANT_TYPE("(a{sa{sv}})"),
        attempt->cancellable,
        handle_saved_settings_reply,
        attempt
    );
}

/* ---- lifetime */

struct network_connection_requests *
network_connection_requests_create(
    GDBusConnection                                  *connection,
    const struct network_connection_requests_handler *handler,
    void                                             *user_data
)
{
    struct network_connection_requests *requests = g_new0(struct network_connection_requests, 1);

    *requests = (struct network_connection_requests){
        .connection  = g_object_ref(connection),
        .cancellable = g_cancellable_new(),
        .attempts    = g_ptr_array_new_with_free_func((GDestroyNotify)free_attempt),
        .handler     = handler,
        .user_data   = user_data,
    };

    return requests;
}

void
network_connection_requests_destroy(
    struct network_connection_requests *requests
)
{
    if (requests == NULL) {
        return;
    }

    g_cancellable_cancel(requests->cancellable);
    g_ptr_array_unref(requests->attempts);
    g_object_unref(requests->cancellable);
    g_object_unref(requests->connection);
    g_free(requests);
}
