#include "tab-groups.h"

struct window_tab_strip {
    GPtrArray *snapped_groups; // struct snapped_window_group, which the tab groups point into
    GPtrArray *workspaces;     // struct window_tab_workspace
};

static void
free_tab_group(
    void *data
)
{
    struct window_tab_group *group = data;

    g_ptr_array_unref(group->windows);
    g_free(group);
}

static void
free_tab_workspace(
    void *data
)
{
    struct window_tab_workspace *workspace = data;

    g_ptr_array_unref(workspace->groups);
    g_free(workspace);
}

static bool
output_shows_workspace(
    const struct compositor_output *output,
    const char                     *workspace_name
)
{
    if (output->windows_on_visible_workspace->len == 0) {
        return false;
    }

    const struct compositor_window *first_window = g_ptr_array_index(output->windows_on_visible_workspace, 0);

    return g_strcmp0(first_window->workspace_name, workspace_name) == 0;
}

/* A workspace without windows never gets an entry, so its windows tell whether it is shown. */
static bool
some_output_shows_workspace(
    const struct compositor_window_tree *tree,
    const char                          *workspace_name
)
{
    for (guint i = 0; i < tree->outputs->len; i++) {
        if (output_shows_workspace(g_ptr_array_index(tree->outputs, i), workspace_name)) {
            return true;
        }
    }

    return false;
}

static struct window_tab_workspace *
find_workspace(
    struct window_tab_strip *strip,
    const char              *workspace_name
)
{
    for (guint i = 0; i < strip->workspaces->len; i++) {
        struct window_tab_workspace *workspace = g_ptr_array_index(strip->workspaces, i);

        if (g_strcmp0(workspace->workspace_name, workspace_name) == 0) {
            return workspace;
        }
    }

    return NULL;
}

static struct window_tab_workspace *
find_or_add_workspace(
    struct window_tab_strip             *strip,
    const struct compositor_window_tree *tree,
    const char                          *workspace_name
)
{
    struct window_tab_workspace *workspace = find_workspace(strip, workspace_name);

    if (workspace != NULL) {
        return workspace;
    }

    workspace = g_new0(struct window_tab_workspace, 1);

    *workspace = (struct window_tab_workspace){
        .workspace_name = workspace_name,
        .is_shown       = some_output_shows_workspace(tree, workspace_name),
        .groups         = g_ptr_array_new_with_free_func(free_tab_group),
    };

    g_ptr_array_add(strip->workspaces, workspace);

    return workspace;
}

static struct window_tab_group *
add_group(
    struct window_tab_workspace       *workspace,
    enum window_tab_arrangement        arrangement,
    const struct snapped_window_group *snapped_group
)
{
    struct window_tab_group *group = g_new0(struct window_tab_group, 1);

    *group = (struct window_tab_group){
        .arrangement   = arrangement,
        .snapped_group = snapped_group,
        .windows       = g_ptr_array_new(),
    };

    g_ptr_array_add(workspace->groups, group);

    return group;
}

static bool
group_matches(
    const struct window_tab_group     *group,
    enum window_tab_arrangement        arrangement,
    const struct snapped_window_group *snapped_group
)
{
    if (group->arrangement != arrangement) {
        return false;
    }

    return group->snapped_group == snapped_group;
}

static struct window_tab_group *
find_or_add_group(
    struct window_tab_workspace       *workspace,
    enum window_tab_arrangement        arrangement,
    const struct snapped_window_group *snapped_group
)
{
    for (guint i = 0; i < workspace->groups->len; i++) {
        struct window_tab_group *group = g_ptr_array_index(workspace->groups, i);

        if (group_matches(group, arrangement, snapped_group)) {
            return group;
        }
    }

    return add_group(workspace, arrangement, snapped_group);
}

static struct window_tab_group *
choose_floating_group(
    struct window_tab_strip        *strip,
    struct window_tab_workspace    *workspace,
    const struct compositor_window *window
)
{
    const struct snapped_window_group *snapped_group = snapped_window_groups_find_window(
        strip->snapped_groups,
        window->container_id
    );

    if (snapped_group == NULL) {
        return add_group(workspace, WINDOW_TAB_ARRANGEMENT_FLOATING_ALONE, NULL);
    }

    return find_or_add_group(workspace, WINDOW_TAB_ARRANGEMENT_SNAPPED_TOGETHER, snapped_group);
}

static struct window_tab_group *
choose_group(
    struct window_tab_strip        *strip,
    struct window_tab_workspace    *workspace,
    const struct compositor_window *window
)
{
    if (window->is_floating) {
        return choose_floating_group(strip, workspace, window);
    }

    return find_or_add_group(workspace, WINDOW_TAB_ARRANGEMENT_TILED_TOGETHER, NULL);
}

static void
place_window(
    struct window_tab_strip             *strip,
    const struct compositor_window_tree *tree,
    const struct compositor_window      *window
)
{
    struct window_tab_workspace *workspace = find_or_add_workspace(strip, tree, window->workspace_name);
    struct window_tab_group     *group     = choose_group(strip, workspace, window);

    g_ptr_array_add(group->windows, (void *)window);
}

static bool
holds_lone_tiled_window(
    const struct window_tab_group *group
)
{
    if (group->arrangement != WINDOW_TAB_ARRANGEMENT_TILED_TOGETHER) {
        return false;
    }

    return group->windows->len < 2;
}

/* Tiled windows are gathered before it is known how many a workspace has. */
static void
mark_lone_tiled_windows(
    void *data,
    void *unused_user_data
)
{
    struct window_tab_workspace *workspace = data;

    for (guint i = 0; i < workspace->groups->len; i++) {
        struct window_tab_group *group = g_ptr_array_index(workspace->groups, i);

        if (holds_lone_tiled_window(group)) {
            group->arrangement = WINDOW_TAB_ARRANGEMENT_TILED_ALONE;
        }
    }
}

static const GPtrArray *
choose_candidate_windows(
    const struct compositor_window_tree *tree,
    const struct compositor_output      *output
)
{
    if (output == NULL) {
        return tree->all_windows;
    }

    return output->windows_on_visible_workspace;
}

static bool
is_listed(
    const struct compositor_window_tree     *tree,
    const struct window_tab_strip_selection *selection,
    const struct compositor_window          *window
)
{
    if (selection->listing == WINDOW_TAB_STRIP_LISTS_FULLSCREEN_WINDOWS) {
        return window->is_fullscreen;
    }

    if (selection->listing == WINDOW_TAB_STRIP_LISTS_UNTITLED_WINDOWS) {
        return !compositor_window_tree_shows_title_bar(tree, window);
    }

    return true;
}

/* A new array borrowing the windows; free it with g_ptr_array_unref(). */
static GPtrArray *
collect_listed_windows(
    const struct compositor_window_tree     *tree,
    const struct window_tab_strip_selection *selection
)
{
    const GPtrArray *candidates = choose_candidate_windows(tree, selection->output);
    GPtrArray       *listed     = g_ptr_array_new();

    for (guint i = 0; i < candidates->len; i++) {
        const struct compositor_window *window = g_ptr_array_index(candidates, i);

        if (is_listed(tree, selection, window)) {
            g_ptr_array_add(listed, (void *)window);
        }
    }

    return listed;
}

static void
add_to_workspace_list(
    GHashTable                     *windows_by_workspace,
    const struct compositor_window *window
)
{
    GPtrArray *workspace_windows = g_hash_table_lookup(windows_by_workspace, window->workspace_name);

    if (workspace_windows == NULL) {
        workspace_windows = g_ptr_array_new();

        g_hash_table_insert(windows_by_workspace, window->workspace_name, workspace_windows);
    }

    g_ptr_array_add(workspace_windows, (void *)window);
}

static void
find_snapped_groups_of_workspace(
    void *unused_workspace_name,
    void *workspace_windows,
    void *user_data
)
{
    struct window_tab_strip        *strip        = user_data;
    const struct compositor_window *first_window = g_ptr_array_index((GPtrArray *)workspace_windows, 0);

    snapped_window_groups_find_floating_on_workspace(workspace_windows, &first_window->workspace_area, strip->snapped_groups);
}

/* Snapped windows are found per workspace, so hidden workspaces group them too. */
static void
find_snapped_groups(
    struct window_tab_strip *strip,
    const GPtrArray         *windows
)
{
    GHashTable *windows_by_workspace = g_hash_table_new_full(g_str_hash, g_str_equal, NULL, (GDestroyNotify)g_ptr_array_unref);

    for (guint i = 0; i < windows->len; i++) {
        add_to_workspace_list(windows_by_workspace, g_ptr_array_index(windows, i));
    }

    g_hash_table_foreach(windows_by_workspace, find_snapped_groups_of_workspace, strip);
    g_hash_table_unref(windows_by_workspace);
}

static struct window_tab_strip *
create_empty_strip(
    const GPtrArray *windows
)
{
    struct window_tab_strip *strip = g_new0(struct window_tab_strip, 1);

    strip->snapped_groups = snapped_window_groups_new();
    strip->workspaces     = g_ptr_array_new_with_free_func(free_tab_workspace);

    find_snapped_groups(strip, windows);

    return strip;
}

struct window_tab_strip *
window_tab_strip_grouping_arrange(
    const struct compositor_window_tree     *tree,
    const struct window_tab_strip_selection *selection
)
{
    g_autoptr(GPtrArray) windows = collect_listed_windows(tree, selection);

    struct window_tab_strip *strip = create_empty_strip(windows);

    for (guint i = 0; i < windows->len; i++) {
        place_window(strip, tree, g_ptr_array_index(windows, i));
    }

    g_ptr_array_foreach(strip->workspaces, mark_lone_tiled_windows, NULL);

    return strip;
}

static int
compare_opening_order(
    const void *first_element,
    const void *second_element
)
{
    const struct compositor_window *first  = *(const struct compositor_window *const *)first_element;
    const struct compositor_window *second = *(const struct compositor_window *const *)second_element;

    return (first->container_id > second->container_id) - (first->container_id < second->container_id);
}

static struct window_tab_strip *
create_strip_without_groups(void)
{
    struct window_tab_strip *strip = g_new0(struct window_tab_strip, 1);

    strip->snapped_groups = snapped_window_groups_new();
    strip->workspaces     = g_ptr_array_new_with_free_func(free_tab_workspace);

    return strip;
}

static struct window_tab_workspace *
add_unnamed_workspace(
    struct window_tab_strip *strip
)
{
    struct window_tab_workspace *workspace = g_new0(struct window_tab_workspace, 1);

    *workspace = (struct window_tab_workspace){
        .workspace_name = "",
        .is_shown       = true,
        .groups         = g_ptr_array_new_with_free_func(free_tab_group),
    };

    g_ptr_array_add(strip->workspaces, workspace);

    return workspace;
}

struct window_tab_strip *
window_tab_strip_grouping_list_as_opened(
    const struct compositor_window_tree     *tree,
    const struct window_tab_strip_selection *selection
)
{
    g_autoptr(GPtrArray) windows = collect_listed_windows(tree, selection);

    struct window_tab_strip *strip = create_strip_without_groups();
    struct window_tab_group *group = add_group(add_unnamed_workspace(strip), WINDOW_TAB_ARRANGEMENT_AS_OPENED, NULL);

    g_ptr_array_extend(group->windows, (GPtrArray *)windows, NULL, NULL);
    g_ptr_array_sort(group->windows, compare_opening_order);

    return strip;
}

void
window_tab_strip_grouping_destroy(
    struct window_tab_strip *strip
)
{
    if (strip == NULL) {
        return;
    }

    g_ptr_array_unref(strip->workspaces);
    g_ptr_array_unref(strip->snapped_groups);
    g_free(strip);
}

GPtrArray *
window_tab_strip_grouping_get_workspaces(
    struct window_tab_strip *strip
)
{
    return strip->workspaces;
}
