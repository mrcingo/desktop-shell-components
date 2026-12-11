#ifndef TYPED_JSON_MEMBER_LOOKUP_H
#define TYPED_JSON_MEMBER_LOOKUP_H

#include <stdbool.h>
#include <stdint.h>

#include <json-glib/json-glib.h>

/** Typed lookups into JSON received from other processes.
 *
 * A member that is missing or holds another type reads as absent instead
 * of tripping json-glib's critical warnings. A NULL object or array reads
 * as empty.
 */

/** Returns the string member, or NULL when absent. */
const char *typed_json_lookup_string_member(JsonObject *object, const char *member_name);
/** Reads an integer member.
 *
 * \param object        the object to look in
 * \param member_name   the member to read
 * \param integer_value receives the value; untouched when absent
 * \return whether the member was present as an integer
 */
bool        typed_json_lookup_integer_member(JsonObject *object, const char *member_name, int64_t *integer_value);
/** Returns the boolean member, or fallback_value when absent. */
bool        typed_json_lookup_boolean_member(JsonObject *object, const char *member_name, bool fallback_value);
/** Returns the array member, or NULL when absent. */
JsonArray  *typed_json_lookup_array_member(JsonObject *object, const char *member_name);
/** Returns the object member, or NULL when absent. */
JsonObject *typed_json_lookup_object_member(JsonObject *object, const char *member_name);

/** Returns the number of elements in array, 0 for NULL. */
guint typed_json_count_array_elements(JsonArray *array);
/** Reads an integer element.
 *
 * \param array         the array to look in
 * \param element_index the index of the element
 * \param integer_value receives the value; untouched when absent
 * \return whether the element was present as an integer
 */
bool  typed_json_lookup_integer_element(JsonArray *array, guint element_index, int64_t *integer_value);

/** Returns the document's root object, or NULL if the root is not an object. */
JsonObject *typed_json_root_object(JsonNode *root_node);

/** Returns the document's root array, or NULL if the root is not an array. */
JsonArray *typed_json_root_array(JsonNode *root_node);

#endif
