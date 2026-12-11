Display arrangement
===================

Drag your monitors into place and lock the arrangement, as in the display
settings of Windows.

- Click SCREENS in the bar (shown with two or more monitors), or run
  ``dsdisplay``.
- Drag a screen to where it stands on your desk. It snaps next to the
  others and lines up with their edges and centers. It moves as soon as you
  drop it.
- Side by side puts every screen in a row, tops in line.
- Where you put them is remembered, as on Windows: whenever the same
  monitors are connected, and after ``swaymsg reload``,
  ``dsdisplayd`` puts them back there, whichever
  port they are plugged into.
- Lock arrangement stops the screens from being dragged by accident.
  Unlock to change it.

Escape closes the window.

Use
---

Installing the package is enough: the keeper starts with sway from
``/etc/sway/config.d/60-dsdisplayd.conf``, and
the status line shows the SCREENS block. Run ``swaymsg reload`` once.

Settings
--------

Optional. In ``~/.config/ds/display.ini``,
copied from ``/etc/xdg/ds/``::

    [keeper]
    restore-locked-arrangements = true
    restore-unlocked-arrangements = true

    [editor]
    snap-distance = 16

Arrangements are kept in
``~/.local/state/ds/saved-displays.ini``.

Resources
---------

The keeper does nothing until monitors change or sway reloads: about 6 MB,
no wakeups while idle. The editor runs only while open.
