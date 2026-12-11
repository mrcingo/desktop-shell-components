wireless_profile_settings_dependency = declare_dependency(
    link_with: static_library(
        'wireless-profile-settings',
        'wireless-profile-settings.c',
        dependencies: [gio_dependency, wireless_network_list_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency, wireless_network_list_dependency],
)
