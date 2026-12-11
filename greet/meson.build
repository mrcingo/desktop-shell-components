executable(
    'dsgreet',
    [
        'app.c',
        'config.c',
        'keyboard.c',
        'main.c',
    ],
    c_args: [
        '-DG_LOG_DOMAIN="dsgreet"',
        '-DINSTALLED_DATA_DIRECTORY="@0@"'.format(shared_data_directory),
        '-DSESSION_ENTRIES_DIRECTORY="@0@"'.format(installation_paths.get('session_entries_directory')),
    ],
    include_directories: include_directories('../include'),
    dependencies: [
        client_dependency,
    ],
    install: true,
)

configure_file(
    input: 'greetd-sway.conf.in',
    output: 'dsgreet.conf',
    configuration: installation_paths,
    install_dir: get_option('sysconfdir') / 'greetd',
)

if scdoc_dependency.found()
    custom_target(
        'dsgreet.1',
        input: configure_file(
            input: 'dsgreet.1.scd.in',
            output: 'dsgreet.1.scd',
            configuration: installation_paths,
        ),
        output: 'dsgreet.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
