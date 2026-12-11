executable(
    'dstheme',
    [
        'main.c',
    ],
    c_args: [],
    include_directories: include_directories('../include'),
    dependencies: [
        common_dependency,
    ],
    install: true,
)

if scdoc_dependency.found()
    custom_target(
        'dstheme.1',
        input: configure_file(
            input: 'dstheme.1.scd.in',
            output: 'dstheme.1.scd',
            configuration: installation_paths,
        ),
        output: 'dstheme.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
