executable(
    'desktop-shell-display-arrangement-keeper',
    [
        'display-arrangement-keeper-application.c',
        'display-arrangement-keeper-main.c',
    ],
    c_args: '-DG_LOG_DOMAIN="display-arrangement-keeper"',
    dependencies: [
        compositor_output_follower_dependency,
        compositor_output_position_commands_dependency,
        display_arrangement_settings_dependency,
        program_command_line_dependency,
        replaced_executable_restart_dependency,
        saved_display_arrangements_dependency,
        single_instance_lock_dependency,
    ],
    install: true,
)

configure_file(
    input: 'display-arrangement-keeper-sway-configuration.conf.in',
    output: '60-desktop-shell-display-arrangement-keeper.conf',
    configuration: installation_paths,
    install_dir: get_option('sysconfdir') / 'sway' / 'config.d',
)

if scdoc_dependency.found()
    custom_target(
        'desktop-shell-display-arrangement-keeper.1',
        input: configure_file(
            input: 'desktop-shell-display-arrangement-keeper.1.scd.in',
            output: 'desktop-shell-display-arrangement-keeper.1.scd',
            configuration: installation_paths,
        ),
        output: 'desktop-shell-display-arrangement-keeper.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
