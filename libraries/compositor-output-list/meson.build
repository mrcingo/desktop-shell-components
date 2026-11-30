compositor_output_list_dependency = declare_dependency(
    link_with: static_library(
        'compositor-output-list',
        'compositor-output-list.c',
        dependencies: [typed_json_member_lookup_dependency, json_glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [json_glib_dependency],
)

test(
    'compositor-output-list',
    executable(
        'test-compositor-output-list',
        'tests/test-compositor-output-list.c',
        dependencies: [compositor_output_list_dependency, json_glib_dependency],
    ),
    protocol: 'tap',
    env: test_environment,
)
