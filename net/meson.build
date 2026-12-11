executable(
    'dsnet',
    [
        'app.c',
        'config.c',
        'main.c',
        'overlay.c',
    ],
    c_args: [
        '-DG_LOG_DOMAIN="dsnet"',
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
        'dsnet.1',
        input: configure_file(
            input: 'dsnet.1.scd.in',
            output: 'dsnet.1.scd',
            configuration: installation_paths,
        ),
        output: 'dsnet.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
