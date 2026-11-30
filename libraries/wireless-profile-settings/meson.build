wireless_profile_settings_dependency = declare_dependency(
    link_with: static_library(
        'wireless-profile-settings',
        'wireless-profile-settings.c',
        dependencies: [gio_dependency, wireless_network_list_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency, wireless_network_list_dependency],
)

test(
    'wireless-profile-settings',
    executable('test-wireless-profile-settings', 'tests/test-wireless-profile-settings.c', dependencies: wireless_profile_settings_dependency),
    protocol: 'tap',
    env: test_environment,
)
