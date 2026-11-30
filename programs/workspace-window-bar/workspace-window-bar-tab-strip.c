#include "workspace-window-bar-tab-strip.h"

/* CSS classes telling how a group's windows share the screen. */
static const char *const arrangement_class_names[] = {
    [WINDOW_TAB_ARRANGEMENT_TILED_TOGETHER]   = "tiled-together",
    [WINDOW_TAB_ARRANGEMENT_SNAPPED_TOGETHER] = "snapped-together",
    [WINDOW_TAB_ARRANGEMENT_TILED_ALONE]      = "tiled-alone",
    [WINDOW_TAB_ARRANGEMENT_FLOATING_ALONE]   = "floating-alone",
};

static GtkWidget *
create_group_box(
    const struct window_tab_group *group
)
{
    GtkWidget *group_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    gtk_widget_add_css_class(group_box, "workspace-window-bar-group");
    gtk_widget_add_css_class(group_box, arrangement_class_names[group->arrangement]);

    return group_box;
}

static void
append_group_windows(
    GtkWidget                                          *container,
    const struct window_tab_group                      *group,
    const struct workspace_window_bar_tab_strip_layout *layout
)
{
    for (guint i = 0; i < group->windows->len; i++) {
        gtk_box_append(
            GTK_BOX(container),
            layout->create_window_entry(layout->user_data, g_ptr_array_index(group->windows, i))
        );
    }
}

static void
append_group(
    GtkWidget                                          *workspace_box,
    const struct window_tab_group                      *group,
    const struct workspace_window_bar_tab_strip_layout *layout
)
{
    if (!layout->joins_groups) {
        append_group_windows(workspace_box, group, layout);
        return;
    }

    GtkWidget *group_box = create_group_box(group);

    append_group_windows(group_box, group, layout);
    gtk_box_append(GTK_BOX(workspace_box), group_box);
}

static GtkWidget *
create_workspace_name(
    const struct window_tab_workspace *workspace
)
{
    GtkWidget *name_label = gtk_label_new(workspace->workspace_name);

    gtk_widget_add_css_class(name_label, "workspace-window-bar-workspace-name");

    return name_label;
}

static GtkWidget *
create_workspace_box(
    const struct window_tab_workspace                  *workspace,
    const struct workspace_window_bar_tab_strip_layout *layout
)
{
    GtkWidget *workspace_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    gtk_widget_add_css_class(workspace_box, "workspace-window-bar-workspace");

    if (workspace->is_shown) {
        gtk_widget_add_css_class(workspace_box, "shown-workspace");
    }

    if (layout->shows_workspace_names) {
        gtk_box_append(GTK_BOX(workspace_box), create_workspace_name(workspace));
    }

    return workspace_box;
}

static void
append_workspace(
    GtkWidget                                          *entry_row,
    const struct window_tab_workspace                  *workspace,
    const struct workspace_window_bar_tab_strip_layout *layout
)
{
    GtkWidget *workspace_box = create_workspace_box(workspace, layout);

    for (guint i = 0; i < workspace->groups->len; i++) {
        append_group(workspace_box, g_ptr_array_index(workspace->groups, i), layout);
    }

    gtk_box_append(GTK_BOX(entry_row), workspace_box);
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
        append_workspace(entry_row, g_ptr_array_index(workspaces, i), layout);
    }
}
