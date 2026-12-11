status_bar_block_encoding_dependency = declare_dependency(
    link_with: static_library(
        'status-bar-block-encoding',
        'status-bar-block-encoding.c',
        dependencies: [json_glib_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [glib_dependency],
)
