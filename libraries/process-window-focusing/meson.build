process_window_focusing_dependency = declare_dependency(
    link_with: static_library(
        'process-window-focusing',
        'process-window-focusing.c',
        dependencies: [compositor_ipc_client_dependency, compositor_window_tree_dependency, process_window_lookup_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: compositor_ipc_client_dependency,
)
