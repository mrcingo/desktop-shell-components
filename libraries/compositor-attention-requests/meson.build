compositor_attention_requests_dependency = declare_dependency(
    link_with: static_library(
        'compositor-attention-requests',
        'compositor-attention-requests.c',
        dependencies: [compositor_ipc_client_dependency, compositor_window_tree_dependency, typed_json_member_lookup_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [compositor_ipc_client_dependency],
)
