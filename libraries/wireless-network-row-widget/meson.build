wireless_network_row_widget_dependency = declare_dependency(
    link_with: static_library(
        'wireless-network-row-widget',
        'wireless-network-row-widget.c',
        dependencies: [
            gtk_dependency,
            widget_box_assembly_dependency,
            wireless_network_list_dependency,
            wireless_password_rules_dependency,
        ],
    ),
    include_directories: include_directories('.'),
    dependencies: [gtk_dependency, wireless_network_list_dependency],
)
