compositor_configuration_directives_dependency = declare_dependency(
    link_with: static_library(
        'compositor-configuration-directives',
        'compositor-configuration-directives.c',
        dependencies: [glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: glib_dependency,
)
