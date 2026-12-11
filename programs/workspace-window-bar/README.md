# Window bar

![Window bar](../../documentation/images/workspace-window-bar.png)

Lists the windows of the current workspace at the bottom of each output.
Click a window to focus it; right-click it for the [window menu](../window-context-menu).

Tabs for every open window, on every workspace, filling the bar's width:

    [bar]
    style = tabs
    windows = all

![Window bar as tabs](../../documentation/images/workspace-window-bar-tabs.png)

Tabs look like the bar's buttons and stay in the order the windows were
opened: a new window goes at the end, and nothing moves when you focus,
tile, snap or float a window. Click a tab to go to its window.

With `order = workspace`, windows are sorted by workspace instead, each
workspace starts with its name, and windows that share the screen (tiled
together, or snapped side by side) sit next to each other, with a gap before
other windows.

## Settings

Optional. In `~/.config/desktop-shell-components/workspace-window-bar.ini`:

    [bar]
    position = top

| Setting                       | Values                                      | Default        |
|-------------------------------|---------------------------------------------|----------------|
| `enabled`                     | `true`, `false`                             | `true`         |
| `position`                    | `bottom`, `top`                             | `bottom`       |
| `height`                      | `auto` (sway bar's `height`, else its space), 10 to 200 | `auto` |
| `label`                       | text with `{name}` `{pid}` `{title}` `{workspace}` | `{name} {pid}` |
| `left-click`                  | `focus`, `close`, `menu`, `nothing`         | `focus`        |
| `middle-click`                | `focus`, `close`, `menu`, `nothing`         | `close`        |
| `right-click`                 | `focus`, `close`, `menu`, `nothing`         | `menu`         |
| `style`                       | `buttons`, `tabs`                           | `buttons`      |
| `windows`                     | `workspace` (the one shown), `all`          | `workspace`    |
| `close-buttons`               | `true`, `false` (an x on each tab)          | `false`        |
| `order`                       | `opened` (never moves), `workspace`         | `opened`       |
| `titled-windows`              | `list`, `leave-out` (title bar on screen)   | `list`         |
| `when-empty`                  | `show`, `hide` (no space while empty)       | `show`         |
| `strip` in `[fullscreen]`     | `true` (name a fullscreen window at the top), `false` | `false` |
| `label` in `[fullscreen]`     | as `label`                                  | `{title} ({pid})` |
| `follow-sway-bar` in `[appearance]` | `true`, `false` (use the GTK theme)   | `true`         |

Apply with `swaymsg reload`.

## Turn it off

Set `enabled = false` under `[bar]` and run `swaymsg reload`.
