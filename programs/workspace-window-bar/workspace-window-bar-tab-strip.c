#include "workspace-window-bar-tab-strip.h"

/* CSS classes telling how a window shares the screen. */
static const char *const arrangement_class_names[] = {
    [WINDOW_TAB_ARRANGEMENT_TILED_TOGETHER]   = "tiled-together",
    [WINDOW_TAB_ARRANGEMENT_SNAPPED_TOGETHER] = "snapped-together",
    [WINDOW_TAB_ARRANGEMENT_TILED_ALONE]      = "tiled-alone",
    [WINDOW_TAB_ARRANGEMENT_FLOATING_ALONE]   = "floating-alone",
    [WINDOW_TAB_ARRANGEMENT_AS_OPENED]        = "as-opened",
};

G_STATIC_ASSERT(G_N_ELEMENTS(arrangement_class_names) == WINDOW_TAB_ARRANGEMENT_AS_OPENED + 1);

static void
append_gap(
    GtkWidget *entry_row
)
{
    GtkWidget *gap = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    gtk_widget_add_css_class(gap, "workspace-window-bar-gap");
    gtk_box_append(GTK_BOX(entry_row), gap);
}

static void
append_group(
    GtkWidget                                          *entry_row,
    const struct window_tab_group                      *group,
    const struct workspace_window_bar_tab_strip_layout *layout
)
{
    for (guint i = 0; i < group->windows->len; i++) {
        GtkWidget *entry = layout->create_window_entry(layout->user_data, g_ptr_array_index(group->windows, i));

        gtk_widget_add_css_class(entry, arrangement_class_names[group->arrangement]);
        gtk_box_append(GTK_BOX(entry_row), entry);
    }
}

static GtkWidget *
create_workspace_name(
    const struct window_tab_workspace *workspace
)
{
    GtkWidget *name_label = gtk_label_new(workspace->workspace_name);

    gtk_widget_add_css_class(name_label, "workspace-window-bar-workspace-name");

    if (workspace->is_shown) {
        gtk_widget_add_css_class(name_label, "shown-workspace");
    }

    return name_label;
}

/* Groups of one workspace are apart; the first follows the workspace's name directly. */
static bool
needs_gap_before_group(
    const struct workspace_window_bar_tab_strip_layout *layout,
    guint                                               group_index
)
{
    if (group_index == 0) {
        return false;
    }

    return layout->separates_groups;
}

static void
append_groups(
    GtkWidget                                          *entry_row,
    const struct window_tab_workspace                  *workspace,
    const struct workspace_window_bar_tab_strip_layout *layout
)
{
    for (guint i = 0; i < workspace->groups->len; i++) {
        if (needs_gap_before_group(layout, i)) {
            append_gap(entry_row);
        }

        append_group(entry_row, g_ptr_array_index(workspace->groups, i), layout);
    }
}

static void
append_workspace(
    GtkWidget                                          *entry_row,
    const struct window_tab_workspace                  *workspace,
    const struct workspace_window_bar_tab_strip_layout *layout
)
{
    if (layout->shows_workspace_names) {
        gtk_box_append(GTK_BOX(entry_row), create_workspace_name(workspace));
    }

    append_groups(entry_row, workspace, layout);
}

void
workspace_window_bar_tab_strip_fill(
    GtkWidget                                          *entry_row,
    struct window_tab_strip                            *strip,
    const struct workspace_window_bar_tab_strip_layout *layout
)
{
    GPtrArray *workspaces = window_tab_strip_grouping_get_workspaces(strip);

    for (guint i = 0; i < workspaces->len; i++) {
        if (i > 0) {
            append_gap(entry_row);
        }

        append_workspace(entry_row, g_ptr_array_index(workspaces, i), layout);
    }
}
