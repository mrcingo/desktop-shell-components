# Network connection chooser

A panel for choosing a network, opened by clicking the network block of the
bar, like the Wi-Fi flyout of Windows.

![The network chooser below the bar](../../documentation/images/network-connection-chooser.png)

- Wi-Fi on or off.
- Networks in reach: click one, then Connect, Disconnect or Forget. New
  networks with a password ask for it; a failed first join is not saved.
- Saved wired and VPN connections: click to connect or disconnect.
- Scan, and Network settings (nm-connection-editor).

A click outside the panel or Escape closes it. It runs only while open.
Needs NetworkManager.

## Use

The [system status line](../system-status-line) opens it with a left click
on the network block, by default. Elsewhere, run:

    desktop-shell-network-connection-chooser

## Settings

Optional. In `~/.config/desktop-shell-components/network-connection-chooser.ini`,
copied from `/etc/xdg/desktop-shell-components/`:

    [panel]
    width = 360
    scan-on-open = true
    settings-command = nm-connection-editor

    [appearance]
    follow-sway-bar = true

The look is in `network-connection-chooser.css`.
