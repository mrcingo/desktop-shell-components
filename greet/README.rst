Login greeter
=============

A login screen for greetd.

Setup
-----

1. In ``/etc/greetd/config.toml``::

       [default_session]
       command = "sway --config /etc/greetd/dsgreet.conf"
       user = "greeter"

2. Set your keyboard layout: ``sudo localectl set-x11-keymap LAYOUT``

3. Optional, to use your sway bar's colors and font::

       dstheme | sudo tee /etc/xdg/ds/theme.css

If it fails, log in with Ctrl+Alt+F2.

Settings
--------

Optional. In ``/etc/xdg/ds/greet.ini``:

- ``username``: a username to fill in. Default: empty.
- ``session``: a session name from the list. Default: first.
- ``follow-system-layout`` in ``[keyboard]``: ``true``, ``false``. Default: ``true``.
