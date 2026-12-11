#ifndef MEMORY_USAGE_READING_H
#define MEMORY_USAGE_READING_H

#include <stdbool.h>
#include <stdint.h>

/** Memory and swap use from /proc/meminfo, in kibibytes. */

struct memory_usage {
    uint64_t total_kibibytes;
    uint64_t available_kibibytes; // what programs can still get without swapping
    uint64_t swap_total_kibibytes;
    uint64_t swap_free_kibibytes;
};

/** Parses the text of /proc/meminfo.
 *
 * Missing swap lines read as no swap.
 *
 * \param memory_information_text the text of /proc/meminfo
 * \param usage                   receives the use
 * \return false unless MemTotal and MemAvailable are present
 */
bool memory_usage_parse(const char *memory_information_text, struct memory_usage *usage);

/** Reads /proc/meminfo.
 *
 * \param usage receives the use
 * \return false when the file cannot be read or lacks MemTotal or MemAvailable
 */
bool memory_usage_read(struct memory_usage *usage);

#endif
