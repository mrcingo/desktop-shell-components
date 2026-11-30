#!/bin/sh
# End-to-end test of the network chooser in a headless compositor: opens it
# with the pointer on the bar, checks that it opens below the bar, that a
# second copy leaves at once, that clicks inside keep it open and that a
# click outside, a click on the bar and Escape each close it. Reports idle
# resource use and takes screenshots.
#
# It reads the machine's real NetworkManager but changes nothing: scanning
# on open is turned off and no network is clicked.
#
# Usage: test-network-chooser-in-headless-compositor.sh BUILD_DIRECTORY OUTPUT_DIRECTORY
set -eu

build_directory=$(realpath "$1")
output_directory=$(realpath "$2")
tools_directory=$(realpath "$(dirname "$0")")
chooser_program="$build_directory/programs/network-connection-chooser/desktop-shell-network-connection-chooser"
pointer_program="$build_directory/development-tools/send-virtual-pointer-events"
keyboard_program="$build_directory/development-tools/send-virtual-key-presses"
settings_file="$output_directory/network-connection-chooser.ini"
chooser_process_id=""

. "$tools_directory/headless-compositor-session.sh"

idle_counters() {
    awk '{ print $14 + $15 }' "/proc/$1/stat"
    awk '/^VmRSS/ { print $2 } /^voluntary_ctxt_switches/ { print $2 }' "/proc/$1/status"
}

report_idle_resource_usage() {
    set -- $(idle_counters "$chooser_process_id")
    sleep 5
    set -- "$@" $(idle_counters "$chooser_process_id")
    echo "chooser: ${5} KiB resident, $(( $4 - $1 )) CPU ticks and $(( $6 - $3 )) wakeups in 5 idle seconds"
}

open_chooser() {
    "$chooser_program" --config "$settings_file" >> "$output_directory/programs.log" 2>&1 &
    chooser_process_id=$!
    started_process_ids="$started_process_ids $chooser_process_id"
    sleep 1.5
}

chooser_is_running() {
    kill -0 "$chooser_process_id" 2> /dev/null
}

expect_chooser_running() {
    if ! chooser_is_running; then
        echo "FAIL: the chooser closed after $1" >&2
        exit 1
    fi

    echo "ok: still open after $1"
}

expect_chooser_closed() {
    sleep 1

    if chooser_is_running; then
        echo "FAIL: the chooser is still open after $1" >&2
        exit 1
    fi

    echo "ok: closed by $1"
}

check_second_copy_exits() {
    timeout 5 "$chooser_program" --config "$settings_file"
    echo "ok: a second copy exited with status $?"
}

# A headless seat has a pointer only while a virtual pointer exists; this one stays for a minute.
keep_a_pointer() {
    "$pointer_program" move:900,10 $(yes wait | head -n 200 | tr '\n' ' ') &
    started_process_ids="$started_process_ids $!"
    sleep 0.5
}

prepare() {
    require_built_programs programs/network-connection-chooser/desktop-shell-network-connection-chooser \
        development-tools/send-virtual-pointer-events development-tools/send-virtual-key-presses
    mkdir -p "$output_directory"
    printf '[panel]\nscan-on-open = false\nsettings-command =\n' > "$settings_file"
    use_source_tree_style_sheets
    start_headless_compositor
    keep_a_pointer
}

# Opened from the middle of the bar, the panel is centered below the pointer: x 720 to 1080.
test_click_inside_then_outside() {
    open_chooser
    grim "$output_directory/chooser-open.png"
    check_second_copy_exits
    report_idle_resource_usage
    "$pointer_program" move:900,80 left-click
    expect_chooser_running "a click on the first network"
    grim "$output_directory/chooser-network-opened.png"
    "$pointer_program" move:400,600 left-click
    expect_chooser_closed "a click outside"
}

test_click_on_bar() {
    "$pointer_program" move:900,10
    open_chooser
    "$pointer_program" left-click
    expect_chooser_closed "a click on the bar"
}

test_escape() {
    open_chooser
    "$keyboard_program" wait wait escape
    expect_chooser_closed "Escape"
}

trap stop_everything_started EXIT
prepare
test_click_inside_then_outside
test_click_on_bar
test_escape
echo "screenshots in $output_directory"
