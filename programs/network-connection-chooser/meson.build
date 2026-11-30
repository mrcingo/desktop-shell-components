executable(
    'desktop-shell-network-connection-chooser',
    [
        'network-connection-chooser-application.c',
        'network-connection-chooser-main.c',
        'network-connection-chooser-overlay.c',
        'network-connection-chooser-settings.c',
    ],
    c_args: [
        '-DG_LOG_DOMAIN="network-connection-chooser"',
        '-DINSTALLED_DATA_DIRECTORY="@0@"'.format(shared_data_directory),
    ],
    dependencies: [
        bar_anchored_panel_placement_dependency,
        compositor_matched_appearance_dependency,
        compositor_state_tracker_dependency,
        layer_shell_window_dependency,
        network_connection_chooser_widget_dependency,
        network_manager_connection_overview_dependency,
        network_manager_connection_requests_dependency,
        per_monitor_objects_dependency,
        program_command_line_dependency,
        program_configuration_file_dependency,
        shared_style_sheets_dependency,
        single_instance_lock_dependency,
        software_rendering_preference_dependency,
    ],
    install: true,
)

if scdoc_dependency.found()
    custom_target(
        'desktop-shell-network-connection-chooser.1',
        input: configure_file(
            input: 'desktop-shell-network-connection-chooser.1.scd.in',
            output: 'desktop-shell-network-connection-chooser.1.scd',
            configuration: installation_paths,
        ),
        output: 'desktop-shell-network-connection-chooser.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
