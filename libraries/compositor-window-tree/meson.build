compositor_window_tree_dependency = declare_dependency(
    link_with: static_library(
        'compositor-window-tree',
        'compositor-window-tree.c',
        dependencies: [redundant_layout_wrapper_finder_dependency, typed_json_member_lookup_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: json_glib_dependency,
)
