toolkit_style_sheet_writer_dependency = declare_dependency(
    link_with: static_library(
        'toolkit-style-sheet-writer',
        'toolkit-style-sheet-writer.c',
        dependencies: theme_palette_dependency,
    ),
    include_directories: include_directories('.'),
    dependencies: theme_palette_dependency,
)

