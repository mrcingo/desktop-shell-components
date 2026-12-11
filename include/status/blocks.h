#ifndef SYSTEM_STATUS_LINE_BLOCKS_H
#define SYSTEM_STATUS_LINE_BLOCKS_H

#include <stdbool.h>

#include <glib.h>

#include "volume.h"
#include "notify-status.h"
#include "readings.h"
#include "services.h"
#include "status/config.h"

/** Everything the status line shows at one moment. */
struct system_status_line_inputs {
    const struct polled_system_values      *polled_values;
    const struct system_service_values     *service_values;
    const struct audio_volume_state        *volume;                      // NULL without volume control
    const struct notification_center_state *notifications;               // NULL when the block is not shown
    int                                     attention_count;             // windows asking for attention; -1 when unknown
    int                                     display_count;               // monitors switched on; -1 when unknown
    bool                                    emphasizes_new_notification; // the first seconds after a notification arrived
    const char                             *keyboard_layout;             // NULL until known
    GDateTime                              *now;
    bool                                    clock_shows_alternate_format;
};

/** Renders one line of the status bar protocol, ready to write.
 *
 * \param settings which blocks to show and how
 * \param inputs   the values to show
 * \return the line; free it with g_free()
 */
char *
system_status_line_render(const struct system_status_line_settings *settings, const struct system_status_line_inputs *inputs);

#endif
