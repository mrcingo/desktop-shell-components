#ifndef COMPOSITOR_WINDOW_TREE_H
#define COMPOSITOR_WINDOW_TREE_H

#include <stdbool.h>
#include <stdint.h>

#include <glib.h>
#include <json-glib/json-glib.h>

/** The parts of the compositor's layout tree (the GET_WINDOW_TREE reply) that desktop components need.
 *
 * Per output, the windows of the visible workspace, and the order in which
 * windows were last focused.
 */

/** A rectangle in layout pixels, as the compositor reports "rect". */
struct compositor_rectangle {
    int x;
    int y;
    int width;
    int height;
};

/** The layout of the container a window sits in. */
enum compositor_container_layout {
    COMPOSITOR_CONTAINER_LAYOUT_UNKNOWN,
    COMPOSITOR_CONTAINER_LAYOUT_SIDE_BY_SIDE,         // splith
    COMPOSITOR_CONTAINER_LAYOUT_ON_TOP_OF_EACH_OTHER, // splitv
    COMPOSITOR_CONTAINER_LAYOUT_TABBED,
    COMPOSITOR_CONTAINER_LAYOUT_STACKED,
};

struct compositor_window {
    int64_t container_id;

    char *application_name; // app_id, X11 class or title, never NULL
    char *title;            // never NULL
    char *workspace_name;   // never NULL
    int   process_id;
    int   title_bar_width; // pixels; 0 when the window shows no title bar
    int   content_x;       // the window below its title bar, borders included, in layout pixels
    int   content_y;
    int   content_width;
    int   content_height;
    int   title_bar_height; // 0 when the window shows no title bar
    int   border_width;     // the border drawn around the content, on each side

    enum compositor_container_layout parent_layout; // UNKNOWN for floating windows

    /** The window's workspace less the bars, in layout pixels; known for hidden workspaces too. */
    struct compositor_rectangle workspace_area;

    char *toplevel_capture_identifier; // NULL if the compositor has none
    bool  has_keyboard_focus;

    bool   is_floating;
    bool   is_fullscreen;
    bool   is_sticky;
    bool   is_x11_window;       // its process_id is then the X server's, shared by every X11 window
    bool   draws_own_title_bar; // client-side decorations: the compositor draws no title bar for it
    char **marks;               // never NULL; may be empty
    bool   is_urgent;           // the window asked for attention
    bool   is_visible;          // shown now, not a hidden tab or on a hidden workspace
};

struct compositor_output {
    char *output_name; // the connector name, such as eDP-1
    int   output_x;    // top-left corner, in layout pixels
    int   output_y;

    struct compositor_rectangle output_area;
    struct compositor_rectangle workspace_area; // of the visible workspace: the output less the bars
    bool                        contains_focused_workspace;
    /** Space that panels such as a top bar reserve above the workspace. */
    int space_reserved_above_workspace;
    /** Tiled windows in layout order, then floating ones. */
    GPtrArray *windows_on_visible_workspace; // struct compositor_window
};

struct compositor_window_tree {
    GPtrArray *outputs;                   // struct compositor_output
    GPtrArray *all_windows;               // struct compositor_window on every workspace
    GArray    *window_ids_in_focus_order; // int64_t, most recent first
    /** int64_t: containers wrapped by a container that holds nothing else; see wrappers.h. */
    GArray *redundant_wrapper_child_ids;
};

/** Reads a GET_WINDOW_TREE reply.
 *
 * \param root_node the reply
 * \return the tree, or NULL if root_node is not a window tree; free it with
 *         compositor_window_tree_destroy()
 */
struct compositor_window_tree *compositor_window_tree_parse(JsonNode *root_node);
/** Frees tree. NULL is ignored. */
void                           compositor_window_tree_destroy(struct compositor_window_tree *tree);

/** Returns the output named output_name, or NULL. */
const struct compositor_output *
compositor_window_tree_find_output_by_name(const struct compositor_window_tree *tree, const char *output_name);
/** Returns the output with the focused workspace, or NULL. */
const struct compositor_output *compositor_window_tree_find_focused_output(const struct compositor_window_tree *tree);

/** Returns whether a window node is named after its title, so a title change renames it.
 *
 * \param window_node the window, as found in the tree or in a window event's "container"
 * \return whether the name comes from the title
 */
bool compositor_window_name_comes_from_title(JsonObject *window_node);

/** Copies a window deeply, to keep it past the tree it came from.
 *
 * \param window the window
 * \return the copy; free it with compositor_window_free()
 */
struct compositor_window *compositor_window_copy(const struct compositor_window *window);
/** Frees window. NULL is ignored. */
void                      compositor_window_free(struct compositor_window *window);

/** Returns whether the window carries mark. */
bool compositor_window_has_mark(const struct compositor_window *window, const char *mark);

/** Returns the window with the container ID on any workspace, or NULL. */
const struct compositor_window *
compositor_window_tree_find_window(const struct compositor_window_tree *tree, int64_t container_id);

/** Returns the window with the mark on any workspace, or NULL. */
const struct compositor_window *
compositor_window_tree_find_marked_window(const struct compositor_window_tree *tree, const char *mark);

/** Returns the output showing the window, or NULL when its workspace is hidden. */
const struct compositor_output *
compositor_window_tree_find_output_showing_window(const struct compositor_window_tree *tree, int64_t container_id);

/** Returns whether the window's title bar is on screen, so it names the window already.
 *
 * A hidden tab's title bar counts as on screen.
 */
bool compositor_window_tree_shows_title_bar(const struct compositor_window_tree *tree, const struct compositor_window *window);

/** Formats the label desktop components show for a window: "foot 4123".
 *
 * \param window the window
 * \return the label; free it with g_free()
 */
char *compositor_window_format_name_and_process_id(const struct compositor_window *window);

#endif
