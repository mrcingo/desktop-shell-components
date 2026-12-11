innermost_edge_panel_space_dependency = declare_dependency(
    link_with: static_library(
        'innermost-edge-panel-space',
        'innermost-edge-panel-space.c',
        dependencies: [layer_shell_window_dependency, wayland_client_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: layer_shell_window_dependency,
)
