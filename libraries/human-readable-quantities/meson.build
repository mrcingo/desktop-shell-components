human_readable_quantities_dependency = declare_dependency(
    link_with: static_library(
        'human-readable-quantities',
        'human-readable-quantities.c',
        dependencies: [glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [glib_dependency],
)
