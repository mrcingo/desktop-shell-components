display_arrangement_settings_dependency = declare_dependency(
    link_with: static_library(
        'display-arrangement-settings',
        'display-arrangement-settings.c',
        dependencies: [program_configuration_file_dependency, glib_dependency],
    ),
    include_directories: include_directories('.'),
)
