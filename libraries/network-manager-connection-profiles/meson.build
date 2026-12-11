network_manager_connection_profiles_dependency = declare_dependency(
    link_with: static_library(
        'network-manager-connection-profiles',
        'network-manager-connection-profiles.c',
        dependencies: [system_bus_properties_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency],
)
