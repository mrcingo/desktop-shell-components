executable(
    'dsdisplay',
    [
        'app.c',
        'main.c',
        'window.c',
    ],
    c_args: [
        '-DG_LOG_DOMAIN="dsdisplay"',
        '-DINSTALLED_DATA_DIRECTORY="@0@"'.format(shared_data_directory),
    ],
    include_directories: include_directories('../include'),
    dependencies: [
        client_dependency,
    ],
    install: true,
)

if scdoc_dependency.found()
    custom_target(
        'dsdisplay.1',
        input: configure_file(
            input: 'dsdisplay.1.scd.in',
            output: 'dsdisplay.1.scd',
            configuration: installation_paths,
        ),
        output: 'dsdisplay.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
