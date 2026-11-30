compositor_output_follower_dependency = declare_dependency(
    link_with: static_library(
        'compositor-output-follower',
        'compositor-output-follower.c',
        dependencies: [compositor_ipc_client_dependency, compositor_output_list_dependency, typed_json_member_lookup_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [compositor_output_list_dependency, gio_dependency],
)

test(
    'compositor-output-follower',
    executable(
        'test-compositor-output-follower',
        'tests/test-compositor-output-follower.c',
        dependencies: [compositor_output_follower_dependency, compositor_ipc_message_format_dependency, gio_dependency],
    ),
    protocol: 'tap',
    env: test_environment,
)
