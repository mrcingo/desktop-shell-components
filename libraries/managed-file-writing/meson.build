managed_file_writing_dependency = declare_dependency(
    link_with: static_library(
        'managed-file-writing',
        'managed-file-writing.c',
        dependencies: gio_dependency,
    ),
    include_directories: include_directories('.'),
    dependencies: glib_dependency,
)
