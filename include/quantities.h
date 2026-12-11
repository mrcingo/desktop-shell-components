#ifndef HUMAN_READABLE_QUANTITIES_H
#define HUMAN_READABLE_QUANTITIES_H

#include <stdint.h>

/** Short texts for quantities shown in narrow places such as a status bar.
 *
 * Free every result with g_free().
 */

/** Formats a byte size in binary units with one decimal below ten.
 *
 * \param bytes the size
 * \return such as "512B", "1.2K", "830K" or "15G"
 */
char *human_readable_byte_size(uint64_t bytes);

/** Formats a duration in hours and minutes.
 *
 * \param seconds the duration; negative durations read as 0m
 * \return such as "2h 15m", "45m" or "0m"
 */
char *human_readable_duration(int64_t seconds);

#endif
