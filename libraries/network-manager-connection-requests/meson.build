network_manager_connection_requests_dependency = declare_dependency(
    link_with: static_library(
        'network-manager-connection-requests',
        'network-manager-connection-requests.c',
        dependencies: [system_bus_properties_dependency, wireless_profile_settings_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency, wireless_profile_settings_dependency],
)

test(
    'network-manager-connection-requests',
    executable(
        'test-network-manager-connection-requests',
        'tests/test-network-manager-connection-requests.c',
        dependencies: network_manager_connection_requests_dependency,
    ),
    protocol: 'tap',
    env: test_environment,
)
