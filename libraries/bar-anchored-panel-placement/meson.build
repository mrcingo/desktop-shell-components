bar_anchored_panel_placement_dependency = declare_dependency(
    link_with: static_library('bar-anchored-panel-placement', 'bar-anchored-panel-placement.c'),
    include_directories: include_directories('.'),
)

test(
    'bar-anchored-panel-placement',
    executable(
        'test-bar-anchored-panel-placement',
        'tests/test-bar-anchored-panel-placement.c',
        dependencies: [bar_anchored_panel_placement_dependency, glib_dependency],
    ),
    protocol: 'tap',
    env: test_environment,
)
