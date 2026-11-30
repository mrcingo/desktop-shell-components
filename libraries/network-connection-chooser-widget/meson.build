network_connection_chooser_widget_dependency = declare_dependency(
    link_with: static_library(
        'network-connection-chooser-widget',
        'network-connection-chooser-widget.c',
        dependencies: [
            gtk_dependency,
            network_manager_connection_overview_dependency,
            network_manager_connection_requests_dependency,
            network_profile_row_widget_dependency,
            wireless_network_row_widget_dependency,
            widget_box_assembly_dependency,
        ],
    ),
    include_directories: include_directories('.'),
    dependencies: [
        gtk_dependency,
        network_manager_connection_overview_dependency,
        network_manager_connection_requests_dependency,
    ],
)

executable(
    'network-connection-chooser-widget-preview',
    'development-preview/network-connection-chooser-widget-preview.c',
    dependencies: [
        layer_shell_window_dependency,
        network_connection_chooser_widget_dependency,
        shared_style_sheets_dependency,
    ],
    build_by_default: false,
)
