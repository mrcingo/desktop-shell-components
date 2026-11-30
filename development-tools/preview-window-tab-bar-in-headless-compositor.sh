#!/bin/sh
# Shows the window bar as tabs listing every workspace, in a headless
# compositor: workspace 1 holds two tiled terminals and a floating one,
# workspace 2 two floating terminals snapped to the halves, workspace 3 one
# terminal. Saves a screenshot of the bar's left WIDTH pixels (default 1920).
#
# Usage: preview-window-tab-bar-in-headless-compositor.sh BUILD_DIRECTORY SCREENSHOT [WIDTH]
set -eu

build_directory=$(realpath "$1")
screenshot_path=$(realpath "$2")
screenshot_width=${3:-1920}
output_directory=$(mktemp -d)
tools_directory=$(realpath "$(dirname "$0")")

. "$tools_directory/headless-compositor-session.sh"

run_in_compositor() {
    swaymsg -s "$headless_socket" "$1" > /dev/null
    sleep 0.6
}

open_terminal() {
    run_in_compositor "exec foot -a $1 -T $1 sleep 600"
}

# Floating, filling one half of the workspace, title bar included; positions count from the workspace.
snap_focused_to_half() {
    workspace_height=$(swaymsg -s "$headless_socket" -t get_workspaces -r | python3 -c 'import json, sys; print(next(w for w in json.load(sys.stdin) if w["focused"])["rect"]["height"])')
    run_in_compositor "floating enable, resize set width 960 px height $workspace_height px, move position $1 0"
}

open_test_workspaces() {
    open_terminal editor
    open_terminal shell
    open_terminal calculator
    run_in_compositor "floating enable"
    run_in_compositor "workspace 2"
    open_terminal browser
    snap_focused_to_half 0
    open_terminal mail
    snap_focused_to_half 960
    run_in_compositor "workspace 3"
    open_terminal music
    run_in_compositor "workspace 1"
}

write_tab_settings() {
    export XDG_CONFIG_HOME="$output_directory/configuration-home"
    mkdir -p "$XDG_CONFIG_HOME/desktop-shell-components"
    printf '[bar]\nstyle = tabs\nwindows = all\nlabel = {name}\n' > "$XDG_CONFIG_HOME/desktop-shell-components/workspace-window-bar.ini"
}

run_preview() {
    require_built_programs programs/workspace-window-bar/desktop-shell-workspace-window-bar
    start_headless_compositor
    open_test_workspaces
    use_source_tree_style_sheets
    write_tab_settings
    start_in_background "$build_directory/programs/workspace-window-bar/desktop-shell-workspace-window-bar"
    sleep 1.5
    grim -g "0,1170 ${screenshot_width}x30" "$screenshot_path"
}

clean_up() {
    stop_everything_started
    rm -rf "$output_directory"
}

trap clean_up EXIT
run_preview
echo "Saved $screenshot_path"
