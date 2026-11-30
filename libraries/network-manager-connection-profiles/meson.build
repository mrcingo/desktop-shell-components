network_manager_connection_profiles_dependency = declare_dependency(
    link_with: static_library(
        'network-manager-connection-profiles',
        'network-manager-connection-profiles.c',
        dependencies: [system_bus_properties_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency],
)

test(
    'network-manager-connection-profiles',
    executable(
        'test-network-manager-connection-profiles',
        'tests/test-network-manager-connection-profiles.c',
        dependencies: network_manager_connection_profiles_dependency,
    ),
    protocol: 'tap',
    env: test_environment,
)
