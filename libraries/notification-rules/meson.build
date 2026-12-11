notification_rules_dependency = declare_dependency(
    link_with: static_library(
        'notification-rules',
        'notification-rules.c',
        dependencies: [notification_request_dependency, program_configuration_file_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [notification_request_dependency, program_configuration_file_dependency],
)
