#ifndef HARDWARE_TEMPERATURE_SENSOR_H
#define HARDWARE_TEMPERATURE_SENSOR_H

#include <stdbool.h>

/** Temperatures from the kernel's hardware monitoring devices.
 *
 * Devices are found by their driver name (such as k10temp for AMD
 * processors), never by their number, which changes between boots.
 */

/** Finds the first temperature input (temp1_input) of a device.
 *
 * \param hardware_monitor_directory normally /sys/class/hwmon
 * \param sensor_name                the device's driver name, such as k10temp
 * \return the input's path, or NULL; free it with g_free()
 */
char *hardware_temperature_sensor_find(const char *hardware_monitor_directory, const char *sensor_name);

/** Reads a temperature input.
 *
 * \param input_path the input, as found by hardware_temperature_sensor_find()
 * \param celsius    set to whole degrees Celsius
 * \return false if the input cannot be read
 */
bool hardware_temperature_sensor_read_celsius(const char *input_path, int *celsius);

#endif
