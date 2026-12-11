executable(
    'dsnotify',
    [
        'app.c',
        'config.c',
        'main.c',
    ],
    c_args: [
        '-DG_LOG_DOMAIN="dsnotify"',
        '-DINSTALLED_DATA_DIRECTORY="@0@"'.format(shared_data_directory),
        '-DPROJECT_VERSION="@0@"'.format(meson.project_version()),
    ],
    include_directories: include_directories('../include'),
    dependencies: [
        common_dependency,
        json_glib_dependency,
    ],
    install: true,
)

configure_file(
    input: 'sway.conf.in',
    output: '60-dsnotify.conf',
    configuration: installation_paths,
    install_dir: get_option('sysconfdir') / 'sway' / 'config.d',
)

if scdoc_dependency.found()
    custom_target(
        'dsnotify.1',
        input: configure_file(
            input: 'dsnotify.1.scd.in',
            output: 'dsnotify.1.scd',
            configuration: installation_paths,
        ),
        output: 'dsnotify.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
