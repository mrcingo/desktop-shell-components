single_instance_lock_dependency = declare_dependency(
    link_with: static_library(
        'single-instance-lock',
        'single-instance-lock.c',
        dependencies: glib_dependency,
    ),
    include_directories: include_directories('.'),
)
