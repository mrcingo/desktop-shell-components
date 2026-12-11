clock_boundary_timing_dependency = declare_dependency(
    link_with: static_library(
        'clock-boundary-timing',
        'clock-boundary-timing.c',
        dependencies: [glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [glib_dependency],
)
