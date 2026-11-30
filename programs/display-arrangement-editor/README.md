# Display arrangement

Drag your monitors into place and lock the arrangement, as in the display
settings of Windows.

- Click **SCREENS** in the bar (shown with two or more monitors), or run
  `desktop-shell-display-arrangement-editor`.
- Drag a screen to where it stands on your desk. It snaps next to the
  others and lines up with their edges and centers. It moves as soon as you
  drop it.
- **Side by side** puts every screen in a row, tops in line.
- **Lock arrangement** keeps it: whenever the same monitors are connected,
  `desktop-shell-display-arrangement-keeper` puts them back there, whichever
  port they are plugged into. **Unlock** to change it.

Escape closes the window.

## Use

Installing the package is enough: the keeper starts with sway from
`/etc/sway/config.d/60-desktop-shell-display-arrangement-keeper.conf`, and
the status line shows the SCREENS block. Run `swaymsg reload` once.

## Settings

Optional. In `~/.config/desktop-shell-components/display-arrangement.ini`,
copied from `/etc/xdg/desktop-shell-components/`:

    [keeper]
    restore-locked-arrangements = true

    [editor]
    snap-distance = 16

Locked arrangements are kept in
`~/.local/state/desktop-shell-components/saved-display-arrangements.ini`.

## Resources

The keeper does nothing until monitors change or sway reloads: about 6 MB,
no wakeups while idle. The editor runs only while open.
