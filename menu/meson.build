executable(
    'dsmenu',
    [
        'app.c',
        'config.c',
        'main.c',
        'overlay.c',
    ],
    c_args: [
        '-DG_LOG_DOMAIN="dsmenu"',
        '-DINSTALLED_DATA_DIRECTORY="@0@"'.format(shared_data_directory),
    ],
    include_directories: include_directories('../include'),
    dependencies: [
        client_dependency,
    ],
    install: true,
)

configure_file(
    input: 'sway.conf.in',
    output: '60-dsmenu.conf',
    configuration: installation_paths,
    install_dir: get_option('sysconfdir') / 'sway' / 'config.d',
)

if scdoc_dependency.found()
    custom_target(
        'dsmenu.1',
        input: configure_file(
            input: 'dsmenu.1.scd.in',
            output: 'dsmenu.1.scd',
            configuration: installation_paths,
        ),
        output: 'dsmenu.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
