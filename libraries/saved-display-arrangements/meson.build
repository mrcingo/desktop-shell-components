saved_display_arrangements_dependency = declare_dependency(
    link_with: static_library(
        'saved-display-arrangements',
        'saved-display-arrangements.c',
        dependencies: [compositor_output_list_dependency, glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [compositor_output_list_dependency, glib_dependency],
)
