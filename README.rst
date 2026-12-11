ds
==

Small programs for sway. They take their colors and font from your sway
bar, or from your GTK theme.

- dsbar: the windows of the current workspace, or tabs of every window
- dsswitch: Alt+Tab with live previews
- dstitle: the process ID in each window's title bar
- dsstyle: the shared look for GTK applications, the lock screen, prompts
- dsmenu: right-click a title bar: force close, copy PID, screenshot
- dssnap: Win+arrow snapping and tidy layouts
- dsdisplay, dsdisplayd: drag monitors into place and keep them there
- dstray: clicking a tray icon brings up its window
- dsstatus: network, battery, CPU, memory and more in the sway bar
- dsnotify: notifications with sounds, shown in the status line
- dsnet: choose a Wi-Fi network, VPN or wired connection
- dsgreet: a login screen for greetd
- dstheme: prints the sway bar's colors as a style sheet

Each has a README in its folder and a man page.

Layout
------

- common/: code every program shares; nothing here draws
- client/: code shared by the programs that draw
- include/: headers
- protocols/: Wayland protocol code, generated at build time
- static/: style sheets, example settings, sounds, policy
- packaging/: the Arch Linux package
- one folder per program

Install
-------

Arch Linux::

    cd packaging
    makepkg -si
    swaymsg reload

Other systems::

    meson setup build --prefix=/usr --sysconfdir=/etc
    meson compile -C build
    sudo meson install -C build

Needs sway 1.12, gtk4 4.16, gtk4-layer-shell and json-glib.

Configure
---------

Optional. In ``~/.config/ds/``:

- ``PROGRAM.ini``: settings, copied from ``/etc/xdg/ds/``
- ``theme.css``: colors and font
- ``PROGRAM.css``: a program's look

Then run ``swaymsg reload``. Colors are CSS variables; set only the ones you
want::

    :root {
        --theme-background-color: #222222;
        --theme-text-color: #eeeeee;
        --theme-accent-color: #005577;
    }

License
-------

0BSD.
