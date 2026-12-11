utility_program_style_writer_dependency = declare_dependency(
    link_with: static_library(
        'utility-program-style-writer',
        'utility-program-style-writer.c',
        dependencies: theme_palette_dependency,
    ),
    include_directories: include_directories('.'),
    dependencies: theme_palette_dependency,
)
