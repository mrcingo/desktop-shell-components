shared_memory_buffer_dependency = declare_dependency(
    link_with: static_library(
        'shared-memory-buffer',
        'shared-memory-buffer.c',
        dependencies: glib_dependency,
    ),
    include_directories: include_directories('.'),
    dependencies: glib_dependency,
)
