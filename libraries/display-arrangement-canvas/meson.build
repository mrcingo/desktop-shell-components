display_arrangement_canvas_dependency = declare_dependency(
    link_with: static_library(
        'display-arrangement-canvas',
        'display-arrangement-canvas.c',
        dependencies: [compositor_output_list_dependency, display_arrangement_geometry_dependency, gtk_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [compositor_output_list_dependency, gtk_dependency, meson.get_compiler('c').find_library('m')],
)
