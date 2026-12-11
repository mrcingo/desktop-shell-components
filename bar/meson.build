executable(
    'dsbar',
    [
        'app.c',
        'config.c',
        'fullscreen.c',
        'main.c',
        'panel.c',
        'tabs.c',
    ],
    c_args: [
        '-DG_LOG_DOMAIN="dsbar"',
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
    output: '60-dsbar.conf',
    configuration: installation_paths,
    install_dir: get_option('sysconfdir') / 'sway' / 'config.d',
)

if scdoc_dependency.found()
    custom_target(
        'dsbar.1',
        input: configure_file(
            input: 'dsbar.1.scd.in',
            output: 'dsbar.1.scd',
            configuration: installation_paths,
        ),
        output: 'dsbar.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
