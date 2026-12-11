# Installed as they are: style sheets, example settings, sounds, policy.
install_data(
    'theme.css',
    'bar.css',
    'display.css',
    'greet.css',
    'menu.css',
    'net.css',
    'snap.css',
    'switch.css',
    install_dir: shared_data_directory,
)

install_data(
    'config/bar.ini',
    'config/display.ini',
    'config/greet.ini',
    'config/menu.ini',
    'config/net.ini',
    'config/notify.ini',
    'config/snap.ini',
    'config/status.ini',
    'config/style.ini',
    'config/switch.ini',
    'config/title.ini',
    'config/tray.ini',
    install_dir: get_option('sysconfdir') / 'xdg' / meson.project_name(),
)

# Made from sine waves at build time and dedicated to the public domain (CC0).
custom_target(
    'sounds',
    output: ['notification-chime.wav', 'notification-critical-chime.wav'],
    command: [find_program('python3'), files('sounds.py'), '@OUTDIR@'],
    install: true,
    install_dir: shared_data_directory,
)

# A system policy changes behaviour for every user, so it is installed only on request.
if get_option('drive-mount-policy')
    install_data('50-ds-mount.rules', install_dir: get_option('datadir') / 'polkit-1' / 'rules.d')
endif
