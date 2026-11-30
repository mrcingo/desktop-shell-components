executable(
    'desktop-shell-display-arrangement-editor',
    [
        'display-arrangement-editor-application.c',
        'display-arrangement-editor-main.c',
        'display-arrangement-editor-window.c',
    ],
    c_args: [
        '-DG_LOG_DOMAIN="display-arrangement-editor"',
        '-DINSTALLED_DATA_DIRECTORY="@0@"'.format(shared_data_directory),
    ],
    dependencies: [
        compositor_matched_appearance_dependency,
        compositor_output_follower_dependency,
        compositor_output_position_commands_dependency,
        display_arrangement_canvas_dependency,
        display_arrangement_geometry_dependency,
        display_arrangement_settings_dependency,
        program_command_line_dependency,
        saved_display_arrangements_dependency,
        shared_style_sheets_dependency,
        single_instance_lock_dependency,
        software_rendering_preference_dependency,
    ],
    install: true,
)

if scdoc_dependency.found()
    custom_target(
        'desktop-shell-display-arrangement-editor.1',
        input: configure_file(
            input: 'desktop-shell-display-arrangement-editor.1.scd.in',
            output: 'desktop-shell-display-arrangement-editor.1.scd',
            configuration: installation_paths,
        ),
        output: 'desktop-shell-display-arrangement-editor.1',
        command: scdoc_dependency.get_variable('scdoc'),
        feed: true,
        capture: true,
        install: true,
        install_dir: get_option('mandir') / 'man1',
    )
endif
