rendered_text_width_measurement_dependency = declare_dependency(
    link_with: static_library(
        'rendered-text-width-measurement',
        'rendered-text-width-measurement.c',
        dependencies: [dependency('pangocairo')],
    ),
    include_directories: include_directories('.'),
    dependencies: glib_dependency,
)
