system_keyboard_layout_dependency = declare_dependency(
    link_with: static_library(
        'system-keyboard-layout',
        'system-keyboard-layout.c',
        dependencies: gio_dependency,
    ),
    include_directories: include_directories('.'),
)
