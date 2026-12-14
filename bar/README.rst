Window bar
==========

Lists the windows of the current workspace at the bottom of each output.
Click a window to focus it; right-click it for the window menu.

Tabs for every open window, on every workspace, filling the bar's width::

    [bar]
    style = tabs
    windows = all

Tabs look like the bar's buttons and stay in the order the windows were
opened: a new window goes at the end, and nothing moves when you focus,
tile, snap or float a window. Click a tab to go to its window.

With ``order = workspace``, windows are sorted by workspace instead, each
workspace starts with its name, and windows that share the screen (tiled
together, or snapped side by side) sit next to each other, with a gap before
other windows.

Only fullscreen windows, which have no title bar, at the top, and only
while there is one::

    [bar]
    position = top
    lists = fullscreen
    when-empty = hide

Settings
--------

Optional. In ``~/.config/ds/bar.ini``::

    [bar]
    position = top

- ``enabled``: ``true``, ``false``. Default: ``true``.
- ``position``: ``bottom``, ``top``. Default: ``bottom``.
- ``height``: ``auto`` (sway bar's ``height``, else its space), 10 to 200. Default: ``auto``.
- ``label``: text with ``{name}`` ``{pid}`` ``{title}`` ``{workspace}``. Default: ``{name} {pid}``.
- ``left-click``: ``focus``, ``close``, ``menu``, ``nothing``. Default: ``focus``.
- ``middle-click``: ``focus``, ``close``, ``menu``, ``nothing``. Default: ``close``.
- ``right-click``: ``focus``, ``close``, ``menu``, ``nothing``. Default: ``menu``.
- ``style``: ``buttons``, ``tabs``. Default: ``buttons``.
- ``windows``: ``workspace`` (the one shown), ``all``. Default: ``workspace``.
- ``close-buttons``: ``true``, ``false`` (an x on each tab). Default: ``false``.
- ``order``: ``opened`` (never moves), ``workspace``. Default: ``opened``.
- ``lists``: ``every``, ``untitled`` (no title bar on screen), ``fullscreen`` (shown over them). Default: ``every``.
- ``when-empty``: ``show``, ``hide`` (no space while empty). Default: ``show``.
- ``strip`` in ``[fullscreen]``: ``true`` (name a fullscreen window at the top), ``false``. Default: ``false``.
- ``label`` in ``[fullscreen]``: as ``label``. Default: ``{title} ({pid})``.
- ``follow-sway-bar`` in ``[appearance]``: ``true``, ``false`` (use the GTK theme). Default: ``true``.

Apply with ``swaymsg reload``.

Turn it off
-----------

Set ``enabled = false`` under ``[bar]`` and run ``swaymsg reload``.
