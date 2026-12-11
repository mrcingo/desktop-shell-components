#ifndef COMPOSITOR_OUTPUT_POSITION_COMMANDS_H
#define COMPOSITOR_OUTPUT_POSITION_COMMANDS_H

#include "outputs.h"

/** The compositor commands that move monitors.
 *
 * See sway-output(5): "output NAME position X Y", joined with ";".
 */

/** Builds the commands that move monitors to their wanted places.
 *
 * Every monitor of wanted whose place differs in current is moved, matched
 * by connector name; monitors missing from current are left out.
 *
 * \param wanted  the monitors at the places they should have
 * \param current the monitors at the places they have now
 * \return the commands, or NULL when nothing needs to move; free with g_free()
 */
char *compositor_output_position_commands_build(
    const struct compositor_output_list *wanted,
    const struct compositor_output_list *current
);

#endif
