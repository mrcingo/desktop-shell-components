#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include <glib.h>
#include <glib/gstdio.h>

#include "saved-display-arrangements.h"

static const char locked_key[] = "locked";

static const char
    file_comment[] = " Monitor arrangements made or locked in the display arrangement editor, one group per set of\n"
                     " monitors. Each monitor's line holds its x;y place. Unlock in the editor to change them.";

/* Beyond any real arrangement, so a damaged file cannot move a monitor out of reach. */
enum {
    MAXIMUM_SAVED_COORDINATE = 1000000,
};

struct saved_display_arrangements {
    char     *path;
    GKeyFile *key_file;
};

char *
saved_display_arrangements_default_path(
    void
)
{
    return g_build_filename(g_get_user_state_dir(), "desktop-shell-components", "saved-display-arrangements.ini", NULL);
}

static bool
is_safe_key_character(
    char character
)
{
    if (!g_ascii_isprint(character)) {
        return false;
    }

    return strchr("[]=#;", character) == NULL;
}

/* Identities come from monitor firmware; INI group and key names cannot hold every character. */
static char *
sanitize_identity(
    const char *identity
)
{
    char *sanitized = g_strdup(identity);

    for (char *character = sanitized; *character != '\0'; character++) {
        if (!is_safe_key_character(*character)) {
            *character = '_';
        }
    }

    return g_strstrip(sanitized);
}

static int
compare_texts(
    gconstpointer first,
    gconstpointer second
)
{
    return strcmp(*(char *const *)first, *(char *const *)second);
}

/* The same monitors give the same group whatever order they are listed in. */
static char *
build_group_name(
    const struct compositor_output_list *outputs
)
{
    g_auto(GStrv) identities = g_new0(char *, outputs->count + 1);

    for (size_t i = 0; i < outputs->count; i++) {
        identities[i] = sanitize_identity(outputs->outputs[i].identity);
    }

    qsort(identities, outputs->count, sizeof(*identities), compare_texts);

    return g_strjoinv(" + ", identities);
}

/* A file that does not exist yet only means nothing was locked so far. */
static void
warn_about_damaged_file(
    const char   *path,
    const GError *error
)
{
    if (g_error_matches(error, G_FILE_ERROR, G_FILE_ERROR_NOENT)) {
        return;
    }

    g_warning("%s: %s; locked monitor arrangements are ignored until it is fixed or saved again", path, error->message);
}

struct saved_display_arrangements *
saved_display_arrangements_load(
    const char *path
)
{
    struct saved_display_arrangements *arrangements = g_new0(struct saved_display_arrangements, 1);

    g_autoptr(GError) error = NULL;

    arrangements->path     = g_strdup(path);
    arrangements->key_file = g_key_file_new();

    if (!g_key_file_load_from_file(arrangements->key_file, path, G_KEY_FILE_KEEP_COMMENTS, &error)) {
        warn_about_damaged_file(path, error);
    }

    return arrangements;
}

void
saved_display_arrangements_destroy(
    struct saved_display_arrangements *arrangements
)
{
    if (arrangements == NULL) {
        return;
    }

    g_key_file_unref(arrangements->key_file);
    g_free(arrangements->path);
    g_free(arrangements);
}

bool
saved_display_arrangements_is_locked(
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
)
{
    g_autofree char *group_name = build_group_name(outputs);

    if (outputs->count == 0) {
        return false;
    }

    return g_key_file_get_boolean(arrangements->key_file, group_name, locked_key, NULL);
}

static bool
is_saved_coordinate(
    int coordinate
)
{
    if (coordinate < -MAXIMUM_SAVED_COORDINATE) {
        return false;
    }

    return coordinate <= MAXIMUM_SAVED_COORDINATE;
}

static bool
is_saved_place(
    const int *place,
    gsize      value_count
)
{
    if (place == NULL) {
        return false;
    }

    if (value_count != 2) {
        return false;
    }

    if (!is_saved_coordinate(place[0])) {
        return false;
    }

    return is_saved_coordinate(place[1]);
}

static void
move_output_to_saved_place(
    struct compositor_listed_output *output,
    const int                       *place
)
{
    output->x = place[0];
    output->y = place[1];
}

static bool
read_saved_place(
    const struct saved_display_arrangements *arrangements,
    const char                              *group_name,
    struct compositor_listed_output         *output
)
{
    g_autofree char *key = sanitize_identity(output->identity);

    gsize value_count = 0;

    g_autofree int *place = g_key_file_get_integer_list(arrangements->key_file, group_name, key, &value_count, NULL);

    if (!is_saved_place(place, value_count)) {
        return false;
    }

    move_output_to_saved_place(output, place);

    return true;
}

static bool
read_saved_places(
    const struct saved_display_arrangements *arrangements,
    const char                              *group_name,
    struct compositor_output_list           *layout
)
{
    for (size_t i = 0; i < layout->count; i++) {
        if (!read_saved_place(arrangements, group_name, &layout->outputs[i])) {
            return false;
        }
    }

    return true;
}

struct compositor_output_list *
saved_display_arrangements_build_locked_layout(
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
)
{
    if (!saved_display_arrangements_is_locked(arrangements, outputs)) {
        return NULL;
    }

    return saved_display_arrangements_build_remembered_layout(arrangements, outputs);
}

struct compositor_output_list *
saved_display_arrangements_build_remembered_layout(
    const struct saved_display_arrangements *arrangements,
    const struct compositor_output_list     *outputs
)
{
    if (outputs->count == 0) {
        return NULL;
    }

    g_autofree char *group_name = build_group_name(outputs);

    struct compositor_output_list *layout = compositor_output_list_copy(outputs);

    if (!read_saved_places(arrangements, group_name, layout)) {
        g_clear_pointer(&layout, compositor_output_list_destroy);
    }

    return layout;
}

static void
remember_place(
    struct saved_display_arrangements     *arrangements,
    const char                            *group_name,
    const struct compositor_listed_output *output
)
{
    g_autofree char *key = sanitize_identity(output->identity);

    const int place[] = {output->x, output->y};

    g_key_file_set_integer_list(arrangements->key_file, group_name, key, (int *)place, G_N_ELEMENTS(place));
}

/* Replaces what was saved for this set of monitors. */
static void
write_arrangement(
    struct saved_display_arrangements   *arrangements,
    const char                          *group_name,
    const struct compositor_output_list *outputs,
    bool                                 is_locked
)
{
    g_key_file_remove_group(arrangements->key_file, group_name, NULL);
    g_key_file_set_boolean(arrangements->key_file, group_name, locked_key, is_locked);

    for (size_t i = 0; i < outputs->count; i++) {
        remember_place(arrangements, group_name, &outputs->outputs[i]);
    }
}

void
saved_display_arrangements_lock(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs
)
{
    g_autofree char *group_name = build_group_name(outputs);

    if (outputs->count == 0) {
        return;
    }

    write_arrangement(arrangements, group_name, outputs, true);
}

void
saved_display_arrangements_remember(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs
)
{
    g_autofree char *group_name = build_group_name(outputs);

    if (outputs->count == 0) {
        return;
    }

    write_arrangement(arrangements, group_name, outputs, saved_display_arrangements_is_locked(arrangements, outputs));
}

void
saved_display_arrangements_unlock(
    struct saved_display_arrangements   *arrangements,
    const struct compositor_output_list *outputs
)
{
    g_autofree char *group_name = build_group_name(outputs);

    if (!g_key_file_has_group(arrangements->key_file, group_name)) {
        return;
    }

    g_key_file_set_boolean(arrangements->key_file, group_name, locked_key, FALSE);
}

static bool
create_parent_folder(
    const char *path,
    GError    **error
)
{
    g_autofree char *folder = g_path_get_dirname(path);

    if (g_mkdir_with_parents(folder, 0700) == 0) {
        return true;
    }

    g_set_error(error, G_FILE_ERROR, g_file_error_from_errno(errno), "Cannot create %s: %s", folder, g_strerror(errno));

    return false;
}

bool
saved_display_arrangements_save(
    const struct saved_display_arrangements *arrangements,
    GError                                 **error
)
{
    gsize length = 0;

    g_autofree char *text = NULL;

    g_key_file_set_comment(arrangements->key_file, NULL, NULL, file_comment, NULL);

    text = g_key_file_to_data(arrangements->key_file, &length, NULL);

    if (!create_parent_folder(arrangements->path, error)) {
        return false;
    }

    return g_file_set_contents_full(arrangements->path, text, (gssize)length, G_FILE_SET_CONTENTS_CONSISTENT, 0600, error);
}
