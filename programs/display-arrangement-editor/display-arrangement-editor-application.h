#ifndef DISPLAY_ARRANGEMENT_EDITOR_APPLICATION_H
#define DISPLAY_ARRANGEMENT_EDITOR_APPLICATION_H

#include <stdbool.h>

struct display_arrangement_editor_options {
    const char *compositor_socket_path;
    const char *data_directory;
    const char *configuration_override_path; // NULL unless --config was given
    const char *style_sheet_override_path;   // NULL unless --style was given
    const char *saved_arrangements_path;
};

/* Shows the editor until people close it. False if the compositor cannot be reached. */
bool display_arrangement_editor_application_run(const struct display_arrangement_editor_options *options);

/* Brings the window of an editor that is already open to the front. */
void display_arrangement_editor_application_focus_open_window(const char *compositor_socket_path);

#endif
