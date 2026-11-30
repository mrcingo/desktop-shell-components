#ifndef COMPOSITOR_OUTPUT_POSITION_COMMANDS_H
#define COMPOSITOR_OUTPUT_POSITION_COMMANDS_H

#include "compositor-output-list.h"

/*
 * The compositor commands that move monitors, see sway-output(5):
 * "output NAME position X Y", joined with ";".
 */

/*
 * Commands moving every monitor of wanted whose place differs in current,
 * matched by connector name; monitors missing from current are left out.
 * NULL when nothing needs to move. Free with g_free().
 */
char *compositor_output_position_commands_build(
    const struct compositor_output_list *wanted,
    const struct compositor_output_list *current
);

#endif
