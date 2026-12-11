hardware_temperature_sensor_dependency = declare_dependency(
    link_with: static_library(
        'hardware-temperature-sensor',
        'hardware-temperature-sensor.c',
        dependencies: [glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [],
)
