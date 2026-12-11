#ifndef WIDGET_BOX_ASSEMBLY_H
#define WIDGET_BOX_ASSEMBLY_H

#include <gtk/gtk.h>

/** Builds a GtkBox holding the children, in order: one call instead of one per child.
 *
 * \param orientation the box's orientation
 * \param spacing     pixels between the children
 * \param children    the children to append
 * \param child_count the number of children
 * \return the box
 */
GtkWidget *widget_box_assemble(GtkOrientation orientation, int spacing, GtkWidget *const *children, size_t child_count);

#endif
