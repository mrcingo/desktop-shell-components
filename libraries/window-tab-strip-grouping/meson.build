window_tab_strip_grouping_dependency = declare_dependency(
    link_with: static_library(
        'window-tab-strip-grouping',
        'window-tab-strip-grouping.c',
        dependencies: [snapped_window_groups_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [snapped_window_groups_dependency],
)
