# Window bar

![Window bar](../../documentation/images/workspace-window-bar.png)

Lists the windows of the current workspace at the bottom of each output.
Click a window to focus it; right-click it for the [window menu](../window-context-menu).

Browser-like tabs for every open window, on every workspace:

    [bar]
    style = tabs
    windows = all

![Window bar as tabs](../../documentation/images/workspace-window-bar-tabs.png)

Tabs look like the bar's buttons. Each workspace starts with its name.
Windows that share the screen (tiled together, or snapped side by side) sit
next to each other; a gap separates them from other windows. Click a tab to
go to its window, click its x to close it.

## Settings

Optional. In `~/.config/desktop-shell-components/workspace-window-bar.ini`:

    [bar]
    position = top

| Setting                       | Values                                      | Default        |
|-------------------------------|---------------------------------------------|----------------|
| `enabled`                     | `true`, `false`                             | `true`         |
| `position`                    | `bottom`, `top`                             | `bottom`       |
| `height`                      | `auto` (same as sway's bar), 10 to 200      | `auto`         |
| `label`                       | text with `{name}` `{pid}` `{title}` `{workspace}` | `{name} {pid}` |
| `left-click`                  | `focus`, `close`, `menu`, `nothing`         | `focus`        |
| `middle-click`                | `focus`, `close`, `menu`, `nothing`         | `close`        |
| `right-click`                 | `focus`, `close`, `menu`, `nothing`         | `menu`         |
| `style`                       | `buttons`, `tabs`                           | `buttons`      |
| `windows`                     | `workspace` (the one shown), `all`          | `workspace`    |
| `close-buttons`               | `true`, `false` (tabs only)                 | `true`         |
| `follow-sway-bar` in `[appearance]` | `true`, `false` (use the GTK theme)   | `true`         |

Apply with `swaymsg reload`.

## Turn it off

Set `enabled = false` under `[bar]` and run `swaymsg reload`.
