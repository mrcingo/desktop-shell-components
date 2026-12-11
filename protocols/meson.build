# Client code for the Wayland protocols, generated from the descriptions
# that wayland-protocols installs. Each becomes a dependency named after it.

wayland_protocols_directory = dependency(
    'wayland-protocols',
    version: '>=1.40',
).get_variable('pkgdatadir')

wayland_scanner_program = find_program(
    dependency('wayland-scanner', native: true).get_variable('wayland_scanner'),
)

foreach protocol_name : [
    'ext-foreign-toplevel-list-v1',
    'ext-image-capture-source-v1',
    'ext-image-copy-capture-v1',
]
    protocol_family = protocol_name.substring(0, -3)
    protocol_description = (
        wayland_protocols_directory
        / 'staging'
        / protocol_family
        / protocol_name + '.xml'
    )

    client_header = custom_target(
        protocol_name + '-client-protocol.h',
        input: protocol_description,
        output: protocol_name + '-client-protocol.h',
        command: [wayland_scanner_program, 'client-header', '@INPUT@', '@OUTPUT@'],
    )

    interface_code = custom_target(
        protocol_name + '-protocol.c',
        input: protocol_description,
        output: protocol_name + '-protocol.c',
        command: [wayland_scanner_program, 'private-code', '@INPUT@', '@OUTPUT@'],
    )

    set_variable(
        protocol_name.underscorify() + '_protocol_dependency',
        declare_dependency(
            link_with: static_library(
                protocol_name + '-protocol',
                [interface_code, client_header],
                dependencies: wayland_client_dependency,
            ),
            sources: client_header,
            dependencies: wayland_client_dependency,
        ),
    )
endforeach
