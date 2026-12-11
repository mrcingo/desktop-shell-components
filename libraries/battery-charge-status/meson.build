battery_charge_status_dependency = declare_dependency(
    link_with: static_library(
        'battery-charge-status',
        'battery-charge-status.c',
        dependencies: [system_bus_properties_dependency, meson.get_compiler('c').find_library('m')],
    ),
    include_directories: include_directories('.'),
    dependencies: [gio_dependency],
)
