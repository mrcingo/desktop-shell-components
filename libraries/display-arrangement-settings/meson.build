display_arrangement_settings_dependency = declare_dependency(
    link_with: static_library(
        'display-arrangement-settings',
        'display-arrangement-settings.c',
        dependencies: [program_configuration_file_dependency, glib_dependency],
    ),
    include_directories: include_directories('.'),
)

test(
    'display-arrangement-settings',
    executable(
        'test-display-arrangement-settings',
        'tests/test-display-arrangement-settings.c',
        dependencies: [display_arrangement_settings_dependency, glib_dependency],
    ),
    protocol: 'tap',
    env: test_environment,
)
