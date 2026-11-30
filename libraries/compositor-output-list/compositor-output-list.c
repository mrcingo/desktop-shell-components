#include <string.h>

#include <glib.h>

#include "compositor-output-list.h"
#include "typed-json-member-lookup.h"

/* Larger values come from a broken reply, not from a monitor. */
enum {
    MAXIMUM_CONNECTOR_NAME_LENGTH = 64,
    MAXIMUM_OUTPUT_COORDINATE     = 1000000,
    MAXIMUM_OUTPUT_SIZE           = 65536,
};

static const char *const built_in_connector_prefixes[] = {"eDP", "LVDS", "DSI"};

static const char connector_name_characters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.";

static bool
is_connector_name_length(
    size_t length
)
{
    if (length == 0) {
        return false;
    }

    return length <= MAXIMUM_CONNECTOR_NAME_LENGTH;
}

/* Connector names end up in compositor commands, so only plain names are accepted. */
static bool
is_plain_connector_name(
    const char *connector_name
)
{
    if (connector_name == NULL) {
        return false;
    }

    size_t length = strnlen(connector_name, MAXIMUM_CONNECTOR_NAME_LENGTH + 1);

    if (!is_connector_name_length(length)) {
        return false;
    }

    return strspn(connector_name, connector_name_characters) == length;
}

static bool
is_within_bounds(
    int64_t value,
    int     minimum,
    int     maximum
)
{
    if (value < minimum) {
        return false;
    }

    return value <= maximum;
}

static bool
read_bounded_integer(
    JsonObject *object,
    const char *member_name,
    int         minimum,
    int         maximum,
    int        *value
)
{
    int64_t integer_value = 0;

    if (!typed_json_lookup_integer_member(object, member_name, &integer_value)) {
        return false;
    }

    if (!is_within_bounds(integer_value, minimum, maximum)) {
        return false;
    }

    *value = (int)integer_value;

    return true;
}

static bool
read_position(
    JsonObject                      *rectangle,
    struct compositor_listed_output *output
)
{
    if (!read_bounded_integer(rectangle, "x", -MAXIMUM_OUTPUT_COORDINATE, MAXIMUM_OUTPUT_COORDINATE, &output->x)) {
        return false;
    }

    return read_bounded_integer(rectangle, "y", -MAXIMUM_OUTPUT_COORDINATE, MAXIMUM_OUTPUT_COORDINATE, &output->y);
}

static bool
read_rectangle(
    JsonObject                      *output_object,
    struct compositor_listed_output *output
)
{
    JsonObject *rectangle = typed_json_lookup_object_member(output_object, "rect");

    if (!read_position(rectangle, output)) {
        return false;
    }

    if (!read_bounded_integer(rectangle, "width", 1, MAXIMUM_OUTPUT_SIZE, &output->width)) {
        return false;
    }

    return read_bounded_integer(rectangle, "height", 1, MAXIMUM_OUTPUT_SIZE, &output->height);
}

/* The mode only labels the monitor, so a missing one reads as the layout size. */
static void
read_current_mode(
    JsonObject                      *output_object,
    struct compositor_listed_output *output
)
{
    JsonObject *mode = typed_json_lookup_object_member(output_object, "current_mode");

    if (!read_bounded_integer(mode, "width", 1, MAXIMUM_OUTPUT_SIZE, &output->mode_width)) {
        output->mode_width = output->width;
    }

    if (!read_bounded_integer(mode, "height", 1, MAXIMUM_OUTPUT_SIZE, &output->mode_height)) {
        output->mode_height = output->height;
    }
}

static const char *
lookup_text_or_unknown(
    JsonObject *output_object,
    const char *member_name
)
{
    const char *text = typed_json_lookup_string_member(output_object, member_name);

    if (text == NULL) {
        return "Unknown";
    }

    if (text[0] == '\0') {
        return "Unknown";
    }

    return text;
}

static bool
is_built_in_connector(
    const char *connector_name
)
{
    for (size_t i = 0; i < G_N_ELEMENTS(built_in_connector_prefixes); i++) {
        if (g_str_has_prefix(connector_name, built_in_connector_prefixes[i])) {
            return true;
        }
    }

    return false;
}

/* Models such as "0xE3AC" are codes, not names. */
static bool
is_readable_model_name(
    const char *model
)
{
    if (g_str_has_prefix(model, "0x")) {
        return false;
    }

    return strcmp(model, "Unknown") != 0;
}

static char *
name_output_for_people(
    JsonObject *output_object,
    const char *connector_name
)
{
    const char *model = lookup_text_or_unknown(output_object, "model");

    if (is_built_in_connector(connector_name)) {
        return g_strdup("Built-in screen");
    }

    if (!is_readable_model_name(model)) {
        return g_strdup(connector_name);
    }

    return g_utf8_make_valid(model, -1);
}

static char *
build_identity(
    JsonObject *output_object
)
{
    g_autofree char *identity = g_strdup_printf(
        "%s %s %s",
        lookup_text_or_unknown(output_object, "make"),
        lookup_text_or_unknown(output_object, "model"),
        lookup_text_or_unknown(output_object, "serial")
    );

    return g_utf8_make_valid(identity, -1);
}

static bool
is_usable_output(
    JsonObject *output_object
)
{
    if (output_object == NULL) {
        return false;
    }

    if (!typed_json_lookup_boolean_member(output_object, "active", false)) {
        return false;
    }

    return is_plain_connector_name(typed_json_lookup_string_member(output_object, "name"));
}

static bool
read_output(
    JsonObject                      *output_object,
    struct compositor_listed_output *output
)
{
    if (!is_usable_output(output_object)) {
        return false;
    }

    if (!read_rectangle(output_object, output)) {
        return false;
    }

    read_current_mode(output_object, output);

    return true;
}

static void
fill_output_names(
    JsonObject                      *output_object,
    struct compositor_listed_output *output
)
{
    const char *connector_name = typed_json_lookup_string_member(output_object, "name");

    output->connector_name = g_strdup(connector_name);
    output->identity       = build_identity(output_object);
    output->display_name   = name_output_for_people(output_object, connector_name);
}

static void
append_output_from_element(
    struct compositor_output_list *list,
    JsonNode                      *element
)
{
    JsonObject                     *output_object = typed_json_root_object(element);
    struct compositor_listed_output output        = {0};

    if (!read_output(output_object, &output)) {
        return;
    }

    fill_output_names(output_object, &output);

    list->outputs[list->count++] = output;
}

static size_t
count_identity(
    const struct compositor_output_list *list,
    const char                          *identity
)
{
    size_t count = 0;

    for (size_t i = 0; i < list->count; i++) {
        count += strcmp(list->outputs[i].identity, identity) == 0;
    }

    return count;
}

static void
append_connector_to_identity(
    struct compositor_listed_output *output
)
{
    char *unique_identity = g_strdup_printf("%s on %s", output->identity, output->connector_name);

    g_free(output->identity);

    output->identity = unique_identity;
}

/* Two monitors of one model without serial numbers are told apart by where they are plugged in. */
static void
make_identities_unique(
    struct compositor_output_list *list
)
{
    g_autofree bool *is_duplicate = g_new0(bool, list->count + 1);

    for (size_t i = 0; i < list->count; i++) {
        is_duplicate[i] = count_identity(list, list->outputs[i].identity) > 1;
    }

    for (size_t i = 0; i < list->count; i++) {
        if (is_duplicate[i]) {
            append_connector_to_identity(&list->outputs[i]);
        }
    }
}

static struct compositor_output_list *
create_empty_list(
    size_t capacity
)
{
    struct compositor_output_list *list = g_new0(struct compositor_output_list, 1);

    list->outputs = g_new0(struct compositor_listed_output, capacity + 1);

    return list;
}

struct compositor_output_list *
compositor_output_list_from_reply(
    JsonNode *reply_payload
)
{
    JsonArray                     *outputs       = typed_json_root_array(reply_payload);
    guint                          element_count = typed_json_count_array_elements(outputs);
    struct compositor_output_list *list          = create_empty_list(element_count);

    for (guint i = 0; i < element_count; i++) {
        append_output_from_element(list, json_array_get_element(outputs, i));
    }

    make_identities_unique(list);

    return list;
}

static void
copy_output(
    struct compositor_listed_output       *copy,
    const struct compositor_listed_output *original
)
{
    *copy                = *original;
    copy->connector_name = g_strdup(original->connector_name);
    copy->identity       = g_strdup(original->identity);
    copy->display_name   = g_strdup(original->display_name);
}

struct compositor_output_list *
compositor_output_list_copy(
    const struct compositor_output_list *list
)
{
    struct compositor_output_list *copy = create_empty_list(list->count);

    copy->count = list->count;

    for (size_t i = 0; i < list->count; i++) {
        copy_output(&copy->outputs[i], &list->outputs[i]);
    }

    return copy;
}

static void
free_output_names(
    struct compositor_listed_output *output
)
{
    g_free(output->connector_name);
    g_free(output->identity);
    g_free(output->display_name);
}

void
compositor_output_list_destroy(
    struct compositor_output_list *list
)
{
    if (list == NULL) {
        return;
    }

    for (size_t i = 0; i < list->count; i++) {
        free_output_names(&list->outputs[i]);
    }

    g_free(list->outputs);
    g_free(list);
}

static bool
have_same_place(
    const struct compositor_listed_output *first,
    const struct compositor_listed_output *second
)
{
    if (first->x != second->x) {
        return false;
    }

    return first->y == second->y;
}

static bool
have_same_size(
    const struct compositor_listed_output *first,
    const struct compositor_listed_output *second
)
{
    if (first->width != second->width) {
        return false;
    }

    if (first->height != second->height) {
        return false;
    }

    if (first->mode_width != second->mode_width) {
        return false;
    }

    return first->mode_height == second->mode_height;
}

static bool
have_same_geometry(
    const struct compositor_listed_output *first,
    const struct compositor_listed_output *second
)
{
    if (!have_same_place(first, second)) {
        return false;
    }

    return have_same_size(first, second);
}

static bool
are_same_output(
    const struct compositor_listed_output *first,
    const struct compositor_listed_output *second
)
{
    if (strcmp(first->connector_name, second->connector_name) != 0) {
        return false;
    }

    if (strcmp(first->identity, second->identity) != 0) {
        return false;
    }

    return have_same_geometry(first, second);
}

static bool
have_same_outputs(
    const struct compositor_output_list *first,
    const struct compositor_output_list *second
)
{
    for (size_t i = 0; i < first->count; i++) {
        if (!are_same_output(&first->outputs[i], &second->outputs[i])) {
            return false;
        }
    }

    return true;
}

bool
compositor_output_list_equal(
    const struct compositor_output_list *first,
    const struct compositor_output_list *second
)
{
    if (first == NULL) {
        return second == NULL;
    }

    if (second == NULL) {
        return false;
    }

    if (first->count != second->count) {
        return false;
    }

    return have_same_outputs(first, second);
}

const struct compositor_listed_output *
compositor_output_list_find_identity(
    const struct compositor_output_list *list,
    const char                          *identity
)
{
    for (size_t i = 0; i < list->count; i++) {
        if (strcmp(list->outputs[i].identity, identity) == 0) {
            return &list->outputs[i];
        }
    }

    return NULL;
}

const struct compositor_listed_output *
compositor_output_list_find_connector(
    const struct compositor_output_list *list,
    const char                          *connector_name
)
{
    for (size_t i = 0; i < list->count; i++) {
        if (strcmp(list->outputs[i].connector_name, connector_name) == 0) {
            return &list->outputs[i];
        }
    }

    return NULL;
}
