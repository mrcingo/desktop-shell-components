#ifndef SYSTEM_BUS_PROPERTIES_H
#define SYSTEM_BUS_PROPERTIES_H

#include <stdbool.h>
#include <stdint.h>

#include <gio/gio.h>

/** Small, typed access to the properties of system services on D-Bus.
 *
 * Such services are NetworkManager or UPower. Replies come from other
 * processes: a value that is missing or of another type reads as absent,
 * never as a crash or a critical warning. Reads are synchronous with a short
 * timeout and meant for a few properties at a time; services are never
 * started by a read.
 */

/** Reads every property of an interface.
 *
 * \param connection     the bus
 * \param service_name   the service's bus name
 * \param object_path    the object to read
 * \param interface_name the interface whose properties are read
 * \return an a{sv}, or NULL; unref it with g_variant_unref()
 */
GVariant *system_bus_properties_read_all(
    GDBusConnection *connection,
    const char      *service_name,
    const char      *object_path,
    const char      *interface_name
);

/** Calls a method without arguments.
 *
 * \param connection     the bus
 * \param service_name   the service's bus name
 * \param object_path    the object to call
 * \param interface_name the interface of the method
 * \param method_name    the method to call
 * \param reply_type     the expected type of the reply
 * \return the reply, or NULL unless it has reply_type; unref it with g_variant_unref()
 */
GVariant *system_bus_call_without_arguments(
    GDBusConnection    *connection,
    const char         *service_name,
    const char         *object_path,
    const char         *interface_name,
    const char         *method_name,
    const GVariantType *reply_type
);

/** Sets a property without waiting.
 *
 * A refusal is logged once as a message.
 *
 * \param connection     the bus
 * \param service_name   the service's bus name
 * \param object_path    the object to change
 * \param interface_name the interface of the property
 * \param property_name  the property to set
 * \param value          the new value; a floating reference is taken
 */
void system_bus_property_write(
    GDBusConnection *connection,
    const char      *service_name,
    const char      *object_path,
    const char      *interface_name,
    const char      *property_name,
    GVariant        *value
);

/** Reads typed members of an a{sv} dictionary.
 *
 * A NULL dictionary reads as empty, and a member of another type reads as
 * missing. system_bus_dictionary_lookup() returns the member, or NULL, to
 * unref with g_variant_unref(); the boolean lookup returns fallback_value for
 * a missing member; the unsigned lookup returns false for a missing member
 * and then leaves value alone.
 */
GVariant *system_bus_dictionary_lookup(GVariant *dictionary, const char *key, const GVariantType *expected_type);
char     *system_bus_dictionary_lookup_text(GVariant *dictionary, const char *key); // s or o; free with g_free()
bool      system_bus_dictionary_lookup_boolean(GVariant *dictionary, const char *key, bool fallback_value);
bool      system_bus_dictionary_lookup_unsigned(GVariant *dictionary, const char *key, uint32_t *value);

/** Reports every signal a service sends, with the object it concerns.
 *
 * Signals are property changes and objects added or removed, so a reader
 * can refresh. A service that starts, stops or restarts is reported with
 * object_path NULL, meaning that anything may have changed. Callbacks must
 * not destroy the watch.
 */
struct system_bus_service_watch;

/** Starts watching a service.
 *
 * \param connection    the bus
 * \param service_name  the service's bus name
 * \param handle_signal called with the object a signal concerns, or NULL when
 *                      the service started, stopped or restarted
 * \param user_data     passed to handle_signal
 * \return the watch; free it with system_bus_service_watch_destroy()
 */
struct system_bus_service_watch *system_bus_service_watch_create(
    GDBusConnection *connection,
    const char      *service_name,
    void (*handle_signal)(void *user_data, const char *object_path),
    void *user_data
);

/** Stops watching and frees the watch. NULL is ignored. */
void system_bus_service_watch_destroy(struct system_bus_service_watch *watch);

#endif
