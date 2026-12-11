compositor_output_position_commands_dependency = declare_dependency(
    link_with: static_library(
        'compositor-output-position-commands',
        'compositor-output-position-commands.c',
        dependencies: [compositor_output_list_dependency, glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [compositor_output_list_dependency],
)
