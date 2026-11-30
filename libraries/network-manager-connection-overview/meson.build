network_manager_connection_overview_dependency = declare_dependency(
    link_with: static_library(
        'network-manager-connection-overview',
        'network-manager-connection-overview.c',
        dependencies: [
            system_bus_properties_dependency,
            network_manager_connection_profiles_dependency,
            network_manager_wireless_device_dependency,
        ],
    ),
    include_directories: include_directories('.'),
    dependencies: [
        gio_dependency,
        network_manager_connection_profiles_dependency,
        network_manager_wireless_device_dependency,
        wireless_network_list_dependency,
    ],
)

test(
    'network-manager-connection-overview',
    executable(
        'test-network-manager-connection-overview',
        'tests/test-network-manager-connection-overview.c',
        dependencies: network_manager_connection_overview_dependency,
    ),
    protocol: 'tap',
    env: test_environment,
)
