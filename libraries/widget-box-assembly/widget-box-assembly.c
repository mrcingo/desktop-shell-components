#include "widget-box-assembly.h"

GtkWidget *
widget_box_assemble(
    GtkOrientation    orientation,
    int               spacing,
    GtkWidget *const *children,
    size_t            child_count
)
{
    GtkWidget *box = gtk_box_new(orientation, spacing);

    for (size_t i = 0; i < child_count; i++) {
        gtk_box_append(GTK_BOX(box), children[i]);
    }

    return box;
}
