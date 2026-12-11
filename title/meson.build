executable(
    'dstitle',
    [
        'app.c',
        'config.c',
        'main.c',
    ],
    c_args: '-DG_LOG_DOMAIN="dstitle"',
    include_directories: include_directories('../include'),
    dependencies: [
        common_dependency,
    ],
    install: true,
)

configure_file(
    input: 'sway.conf.in',
    output: '60-dstitle.conf',
    configuration: installation_paths,
    install_dir: get_option('sysconfdir') / 'sway' / 'config.d',
)

if scdoc_dependency.found()
    custom_target(
        'dstitle.1',
        input: configure_file(
            input: 'dstitle.1.scd.in',
            output: 'dstitle.1.scd',
            configuration: installation_paths,
        ),
        output: 'dstitle.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
