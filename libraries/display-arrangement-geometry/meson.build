display_arrangement_geometry_dependency = declare_dependency(
    link_with: static_library(
        'display-arrangement-geometry',
        'display-arrangement-geometry.c',
        dependencies: [glib_dependency],
    ),
    include_directories: include_directories('.'),
)

test(
    'display-arrangement-geometry',
    executable(
        'test-display-arrangement-geometry',
        'tests/test-display-arrangement-geometry.c',
        dependencies: [display_arrangement_geometry_dependency, glib_dependency],
    ),
    protocol: 'tap',
    env: test_environment,
)
