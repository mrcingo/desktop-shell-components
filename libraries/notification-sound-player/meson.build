notification_sound_player_dependency = declare_dependency(
    link_with: static_library(
        'notification-sound-player',
        'notification-sound-player.c',
        dependencies: [gio_dependency],
    ),
    include_directories: include_directories('.'),
    dependencies: [glib_dependency],
)
