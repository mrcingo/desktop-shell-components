#ifndef WIDGET_BOX_ASSEMBLY_H
#define WIDGET_BOX_ASSEMBLY_H

#include <gtk/gtk.h>

/* A GtkBox holding the children, in order: one call instead of one per child. */
GtkWidget *widget_box_assemble(GtkOrientation orientation, int spacing, GtkWidget *const *children, size_t child_count);

#endif
