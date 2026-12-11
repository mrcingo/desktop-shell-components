#ifndef MONITOR_CONNECTOR_LOOKUP_H
#define MONITOR_CONNECTOR_LOOKUP_H

#include <gdk/gdk.h>

/** Finds a monitor by its connector.
 *
 * \param display        the display whose monitors to search
 * \param connector_name the connector, such as eDP-1
 * \return the monitor, or NULL when none has that connector
 */
GdkMonitor *monitor_connector_lookup_find(GdkDisplay *display, const char *connector_name);

#endif
