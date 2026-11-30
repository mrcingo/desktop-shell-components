# Development tools

Format the code:

    development-tools/format-all-source-files.sh

Check it (layout, function size, plain ASCII):

    meson test -C build

Test the programs in a headless sway, away from your desktop:

    meson compile -C build send-virtual-key-presses send-virtual-pointer-events
    development-tools/test-window-components-in-headless-compositor.sh build OUTPUT_DIRECTORY

Test the notification daemon on a private session bus, in a headless sway,
with a fake sound player:

    development-tools/test-notification-daemon-in-headless-compositor.sh build OUTPUT_DIRECTORY

Test the network chooser in a headless sway (reads NetworkManager, changes
nothing), or preview it with made-up networks:

    meson compile -C build send-virtual-key-presses send-virtual-pointer-events
    development-tools/test-network-chooser-in-headless-compositor.sh build OUTPUT_DIRECTORY
    meson compile -C build network-connection-chooser-widget-preview
    development-tools/preview-network-chooser-in-headless-compositor.sh build SCREENSHOT [list|wrong-password|failed|off]

Preview the window bar as tabs listing every workspace:

    development-tools/preview-window-tab-bar-in-headless-compositor.sh build SCREENSHOT

Retake the README images:

    meson compile -C build send-virtual-key-presses login-form-widget-preview network-connection-chooser-widget-preview
    development-tools/take-documentation-screenshots.sh build
