# Code shared by the programs that draw: layer-shell surfaces, style,
# window capture, widgets.
client_dependencies = [
    layer_shell_dependency, # must come before libwayland-client when linking
    common_dependency,
    ext_image_capture_source_v1_protocol_dependency,
    ext_image_copy_capture_v1_protocol_dependency,
    gtk_dependency,
    gtk_wayland_dependency,
    wayland_client_dependency,
]

client_library = static_library(
    'client',
    [
        'alt-release.c',
        'arrange-canvas.c',
        'capture.c',
        'edge-space.c',
        'layer.c',
        'login-form.c',
        'look.c',
        'menu-actions.c',
        'menu-popover.c',
        'monitor.c',
        'net-chooser.c',
        'per-monitor.c',
        'pixel-format.c',
        'profile-row.c',
        'shot.c',
        'style-sheets.c',
        'widget-box.c',
        'wifi-row.c',
    ],
    include_directories: include_directories('../include'),
    dependencies: client_dependencies,
)

client_dependency = declare_dependency(
    link_with: client_library,
    include_directories: include_directories('../include'),
    dependencies: client_dependencies,
)
