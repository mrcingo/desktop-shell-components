#ifndef NETWORK_INTERFACE_TRAFFIC_H
#define NETWORK_INTERFACE_TRAFFIC_H

#include <stdbool.h>
#include <stdint.h>

/** Bytes a network interface has received and sent, and the rate between two readings.
 *
 * Read from the kernel's counters in /sys/class/net/INTERFACE/statistics.
 */

struct network_interface_byte_counts {
    uint64_t received_bytes;
    uint64_t transmitted_bytes;
};

/** Reads an interface's byte counters.
 *
 * \param net_class_directory normally /sys/class/net
 * \param interface_name      the interface; names that are not a plain interface name
 *                            (empty, ".", "..", or holding "/") are refused
 * \param counts              set to the counters
 * \return false if the name is refused or the counters cannot be read
 */
bool network_interface_byte_counts_read(
    const char                           *net_class_directory,
    const char                           *interface_name,
    struct network_interface_byte_counts *counts
);

/** Computes the rate between two readings.
 *
 * \param earlier_bytes        the earlier counter
 * \param later_bytes          the later counter
 * \param elapsed_microseconds the time between the readings
 * \return bytes per second; 0 when no time passed or the counter went back (the interface was reset)
 */
uint64_t network_interface_byte_rate(uint64_t earlier_bytes, uint64_t later_bytes, int64_t elapsed_microseconds);

#endif
