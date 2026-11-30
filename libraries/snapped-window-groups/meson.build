snapped_window_groups_dependency = declare_dependency(
    link_with: static_library(
        'snapped-window-groups',
        'snapped-window-groups.c',
        dependencies: [compositor_window_tree_dependency, window_snap_keyboard_steps_dependency, window_snap_placement_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [compositor_window_tree_dependency],
)

test(
    'snapped-window-groups',
    executable(
        'test-snapped-window-groups',
        'tests/test-snapped-window-groups.c',
        dependencies: [snapped_window_groups_dependency, window_snap_keyboard_steps_dependency],
    ),
    protocol: 'tap',
    env: test_environment,
)
