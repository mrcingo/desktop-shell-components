executable(
    'dsstatus',
    [
        'app.c',
        'blocks.c',
        'config.c',
        'main.c',
    ],
    c_args: '-DG_LOG_DOMAIN="dsstatus"',
    include_directories: include_directories('../include'),
    dependencies: [
        common_dependency,
        gio_unix_dependency,
    ],
    install: true,
)

if scdoc_dependency.found()
    custom_target(
        'dsstatus.1',
        input: configure_file(
            input: 'dsstatus.1.scd.in',
            output: 'dsstatus.1.scd',
            configuration: installation_paths,
        ),
        output: 'dsstatus.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
