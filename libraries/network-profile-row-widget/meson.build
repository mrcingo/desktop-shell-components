network_profile_row_widget_dependency = declare_dependency(
    link_with: static_library(
        'network-profile-row-widget',
        'network-profile-row-widget.c',
        dependencies: [gtk_dependency, widget_box_assembly_dependency, network_manager_connection_profiles_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gtk_dependency, network_manager_connection_profiles_dependency],
)
