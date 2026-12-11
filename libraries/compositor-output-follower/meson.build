compositor_output_follower_dependency = declare_dependency(
    link_with: static_library(
        'compositor-output-follower',
        'compositor-output-follower.c',
        dependencies: [compositor_ipc_client_dependency, compositor_output_list_dependency, typed_json_member_lookup_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [compositor_output_list_dependency, gio_dependency],
)
