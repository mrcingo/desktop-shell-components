network_manager_wireless_device_dependency = declare_dependency(
    link_with: static_library(
        'network-manager-wireless-device',
        'network-manager-wireless-device.c',
        dependencies: [system_bus_properties_dependency, wireless_network_list_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency, wireless_network_list_dependency],
)

test(
    'network-manager-wireless-device',
    executable(
        'test-network-manager-wireless-device',
        'tests/test-network-manager-wireless-device.c',
        dependencies: network_manager_wireless_device_dependency,
    ),
    protocol: 'tap',
    env: test_environment,
)
