wireless_network_list_dependency = declare_dependency(
    link_with: static_library('wireless-network-list', 'wireless-network-list.c', dependencies: glib_dependency),
    include_directories: include_directories('.'),
    dependencies: [glib_dependency],
)

test(
    'wireless-network-list',
    executable('test-wireless-network-list', 'tests/test-wireless-network-list.c', dependencies: wireless_network_list_dependency),
    protocol: 'tap',
    env: test_environment,
)
