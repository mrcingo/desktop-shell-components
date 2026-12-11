notification_specification_server_dependency = declare_dependency(
    link_with: static_library(
        'notification-specification-server',
        'notification-specification-server.c',
        dependencies: [notification_request_dependency, gio_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [notification_request_dependency, gio_dependency],
)
