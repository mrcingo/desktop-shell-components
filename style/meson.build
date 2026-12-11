executable(
    'dsstyle',
    [
        'app.c',
        'config.c',
        'main.c',
    ],
    c_args: '-DG_LOG_DOMAIN="dsstyle"',
    include_directories: include_directories('../include'),
    dependencies: [
        common_dependency,
    ],
    install: true,
)

configure_file(
    input: 'sway.conf.in',
    output: '60-dsstyle.conf',
    configuration: installation_paths,
    install_dir: get_option('sysconfdir') / 'sway' / 'config.d',
)

if scdoc_dependency.found()
    custom_target(
        'dsstyle.1',
        input: configure_file(
            input: 'dsstyle.1.scd.in',
            output: 'dsstyle.1.scd',
            configuration: installation_paths,
        ),
        output: 'dsstyle.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
