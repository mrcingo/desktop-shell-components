power_profile_status_dependency = declare_dependency(
    link_with: static_library(
        'power-profile-status',
        'power-profile-status.c',
        dependencies: [system_bus_properties_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency],
)
