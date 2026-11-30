window_tab_strip_grouping_dependency = declare_dependency(
    link_with: static_library(
        'window-tab-strip-grouping',
        'window-tab-strip-grouping.c',
        dependencies: [snapped_window_groups_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [snapped_window_groups_dependency],
)

test(
    'window-tab-strip-grouping',
    executable(
        'test-window-tab-strip-grouping',
        'tests/test-window-tab-strip-grouping.c',
        dependencies: [window_tab_strip_grouping_dependency, window_snap_keyboard_steps_dependency],
    ),
    protocol: 'tap',
    env: test_environment,
)
