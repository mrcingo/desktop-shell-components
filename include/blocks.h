#ifndef STATUS_BAR_BLOCK_ENCODING_H
#define STATUS_BAR_BLOCK_ENCODING_H

#include <stdbool.h>
#include <stddef.h>

/** Writes the status line protocol of i3bar and swaybar.
 *
 * See swaybar-protocol(7): a header, then an endless JSON array whose
 * elements are the blocks shown at one moment. Free every result with
 * g_free().
 */
struct status_bar_block {
    const char *name;                  // reported back in click events
    const char *full_text;             // Pango markup when uses_markup
    const char *color;                 // "#rrggbb", or NULL for the bar's text color
    const char *background;            // "#rrggbb", or NULL for the bar's background
    const char *minimum_width_text;    // the block is at least as wide as this text; NULL for none
    int         separator_block_width; // pixels after the block
    bool        is_urgent;             // drawn in the bar's urgent colors
    bool        uses_markup;
};

/** Encodes the header line and the opening "[" of the endless array.
 *
 * \param reports_clicks true to ask swaybar for click events
 * \return the text; free it with g_free()
 */
char *status_bar_protocol_start(bool reports_clicks);

/** Encodes one element of the endless array.
 *
 * \param blocks      the blocks shown at this moment
 * \param block_count the number of blocks
 * \return a line ending in ",\n"; free it with g_free()
 */
char *status_bar_blocks_encode(const struct status_bar_block *blocks, size_t block_count);

#endif
