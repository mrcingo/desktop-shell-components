Window switcher
===============

Hold Alt and press Tab to move through your windows, then release Alt.
Escape cancels.

Windows snapped side by side (halves, quarters, or tiled next to each
other) share one entry, as on Windows; choosing it brings them all to the
front.

Settings
--------

Optional. In ``~/.config/ds/switch.ini``::

    [switcher]
    windows = all

- ``windows``: ``workspace`` (current one), ``all``. Default: ``workspace``.
- ``order``: ``recent``, ``layout``. Default: ``recent``.
- ``previews``: ``true``, ``false``. Default: ``true``.
- ``preview-width``: 64 to 640 pixels. Default: ``240``.
- ``label``: text with ``{name}`` ``{pid}`` ``{title}`` ``{workspace}``. Default: ``{name} {pid}``.
- ``group-snapped-windows``: ``true``, ``false``. Default: ``true``.
- ``follow-sway-bar`` in ``[appearance]``: ``true``, ``false`` (use the GTK theme). Default: ``true``.

Apply with ``swaymsg reload``.

Keys
----

Set in ``/etc/sway/config.d/60-dsswitch.conf``::

    bindsym Mod1+Tab nop dsswitch next
    bindsym Mod1+Shift+Tab nop dsswitch previous
