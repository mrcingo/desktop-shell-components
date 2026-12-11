network_interface_traffic_dependency = declare_dependency(
    link_with: static_library(
        'network-interface-traffic',
        'network-interface-traffic.c',
        dependencies: [glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [],
)
