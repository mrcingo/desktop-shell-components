#include <glib.h>

#include "compositor-output-position-commands.h"

static bool
needs_moving(
    const struct compositor_listed_output *wanted_output,
    const struct compositor_output_list   *current
)
{
    const struct compositor_listed_output *current_output = compositor_output_list_find_connector(
        current,
        wanted_output->connector_name
    );

    if (current_output == NULL) {
        return false;
    }

    if (current_output->x != wanted_output->x) {
        return true;
    }

    return current_output->y != wanted_output->y;
}

/* Connector names in the list hold only letters, digits, "-", "_" and ".", so they need no quoting. */
static void
append_move_command(
    GString                               *commands,
    const struct compositor_listed_output *wanted_output
)
{
    if (commands->len > 0) {
        g_string_append(commands, "; ");
    }

    g_string_append_printf(
        commands,
        "output %s position %d %d",
        wanted_output->connector_name,
        wanted_output->x,
        wanted_output->y
    );
}

/* Takes ownership of text; NULL when it is empty. */
static char *
free_unless_empty(
    GString *text
)
{
    bool is_empty = text->len == 0;

    return g_string_free(text, is_empty);
}

char *
compositor_output_position_commands_build(
    const struct compositor_output_list *wanted,
    const struct compositor_output_list *current
)
{
    GString *commands = g_string_new(NULL);

    for (size_t i = 0; i < wanted->count; i++) {
        if (needs_moving(&wanted->outputs[i], current)) {
            append_move_command(commands, &wanted->outputs[i]);
        }
    }

    return free_unless_empty(commands);
}
