#!/bin/sh
# Screenshots the network chooser with made-up networks in one state inside
# a headless compositor, to check its look without NetworkManager and
# without the desktop.
#
# Usage: preview-network-chooser-in-headless-compositor.sh BUILD_DIRECTORY SCREENSHOT [list|wrong-password|failed|off]
set -eu

build_directory=$(realpath "$1")
screenshot_path=$(realpath "$2")
chooser_state=${3:-list}
tools_directory=$(realpath "$(dirname "$0")")
output_directory=$(mktemp -d)
preview_program=libraries/network-connection-chooser-widget/network-connection-chooser-widget-preview

. "$tools_directory/headless-compositor-session.sh"

clean_up() {
    stop_everything_started
    rm -rf "$output_directory"
}

take_screenshot() {
    require_built_programs "$preview_program"
    start_headless_compositor
    start_in_background "$build_directory/$preview_program" "$tools_directory/../shared-data" "$chooser_state"
    sleep 1.5
    grim "$screenshot_path"
}

trap clean_up EXIT
take_screenshot
