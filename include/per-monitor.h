#ifndef PER_MONITOR_OBJECTS_H
#define PER_MONITOR_OBJECTS_H

#include <gdk/gdk.h>

/** Keeps exactly one object, such as a panel window, for every connected monitor.
 *
 * Objects are created for monitors that appear and destroyed for monitors
 * that go away, in the same order as GDK lists the monitors.
 */

struct per_monitor_objects;

struct per_monitor_objects_handler {
    void *(*create_object_for_monitor)(void *user_data, GdkMonitor *monitor);
    void (*destroy_object)(void *user_data, void *object);

    /** Called after every change, including the first creation; optional. */
    void (*handle_monitors_changed)(void *user_data, struct per_monitor_objects *objects);
};

/** Creates objects for the monitors connected now.
 *
 * \param display   the display whose monitors are followed
 * \param handler   creates and destroys the objects; not copied, must outlive the objects
 * \param user_data passed to every handler call
 * \return the objects; free with per_monitor_objects_destroy()
 */
struct per_monitor_objects *
per_monitor_objects_create(GdkDisplay *display, const struct per_monitor_objects_handler *handler, void *user_data);

/** Destroys every object and frees objects. NULL is ignored. */
void per_monitor_objects_destroy(struct per_monitor_objects *objects);

/** The number of objects, one per monitor. */
guint per_monitor_objects_count(struct per_monitor_objects *objects);

/** The object of the monitor at monitor_index, in GDK's monitor order. */
void *per_monitor_objects_get_object(struct per_monitor_objects *objects, guint monitor_index);

/** Finds a monitor by its connector.
 *
 * \param objects        the objects
 * \param connector_name the connector, such as eDP-1
 * \return the monitor, or NULL when none has that connector
 */
GdkMonitor *per_monitor_objects_find_monitor_by_connector(struct per_monitor_objects *objects, const char *connector_name);

#endif
