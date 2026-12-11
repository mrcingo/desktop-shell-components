network_manager_status_dependency = declare_dependency(
    link_with: static_library(
        'network-manager-status',
        'network-manager-status.c',
        dependencies: [system_bus_properties_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency],
)
