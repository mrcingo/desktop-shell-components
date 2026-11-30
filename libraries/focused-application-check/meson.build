focused_application_check_dependency = declare_dependency(
    link_with: static_library(
        'focused-application-check',
        'focused-application-check.c',
        dependencies: [compositor_ipc_client_dependency, compositor_window_tree_dependency, process_window_lookup_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [compositor_ipc_client_dependency, compositor_window_tree_dependency],
)

test(
    'focused-application-check',
    executable(
        'test-focused-application-check',
        'tests/test-focused-application-check.c',
        dependencies: [focused_application_check_dependency, compositor_ipc_message_format_dependency],
    ),
    protocol: 'tap',
    env: test_environment,
)
