#ifndef PROCESSOR_USAGE_SAMPLING_H
#define PROCESSOR_USAGE_SAMPLING_H

#include <stdbool.h>
#include <stdint.h>

/** Processor usage of the whole machine from the kernel's time counters in /proc/stat.
 *
 * Two samples taken some time apart give the share of that time the
 * processors were busy.
 */
struct processor_time_totals {
    uint64_t busy_ticks; // everything except idle and waiting for input/output
    uint64_t total_ticks;
};

/** Reads the "cpu" line of /proc/stat text.
 *
 * \param statistics_text the contents of /proc/stat
 * \param totals          receives the counters
 * \return false if the line is missing or malformed
 */
bool processor_time_totals_parse(const char *statistics_text, struct processor_time_totals *totals);

/** Takes a sample from /proc/stat.
 *
 * \param totals receives the counters
 * \return false if the file cannot be read or is malformed
 */
bool processor_time_totals_read(struct processor_time_totals *totals);

/** Computes the busy share between two samples.
 *
 * \param earlier the first sample
 * \param later   the second sample
 * \return 0 to 100; -1 when no time passed or the counters went back
 */
int processor_usage_percent(const struct processor_time_totals *earlier, const struct processor_time_totals *later);

#endif
