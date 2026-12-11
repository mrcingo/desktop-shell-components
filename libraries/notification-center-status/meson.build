notification_center_status_dependency = declare_dependency(
    link_with: static_library(
        'notification-center-status',
        'notification-center-status.c',
        dependencies: [system_bus_properties_dependency, gio_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency],
)
