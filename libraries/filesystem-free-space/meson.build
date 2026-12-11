filesystem_free_space_dependency = declare_dependency(
    link_with: static_library(
        'filesystem-free-space',
        'filesystem-free-space.c',
        dependencies: [glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [],
)
