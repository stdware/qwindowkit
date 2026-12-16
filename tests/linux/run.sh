#!/usr/bin/env bash
# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

set -euo pipefail
runtime=$(mktemp -d)
export XDG_RUNTIME_DIR="$runtime"
pids=()
cleanup() {
    for pid in "${pids[@]}"; do
        kill "$pid" 2>/dev/null || true
    done
    wait || true
    rm -rf -- "$runtime"
}
trap cleanup EXIT
# Keep all desktop services under the same cleanup and readiness deadline.
start_service() {
    local probe=$1
    shift
    "$@" &
    pids+=("$!")
    local attempt
    for ((attempt=0; attempt<100; ++attempt)); do
        if "$probe"; then return 0; fi
        sleep 0.1
    done
    "$probe"
}
display_ready() { [[ -s "$runtime/display" ]]; }
manager_ready() { xprop -root _NET_SUPPORTING_WM_CHECK | grep -q 'window id'; }
wayland_ready() { [[ -S "$runtime/$WAYLAND_DISPLAY" ]]; }

start_service display_ready Xvfb -displayfd 3 -screen 0 1600x1200x24 -nolisten tcp 3>"$runtime/display"
export DISPLAY=":$(cat "$runtime/display")"
start_service manager_ready openbox --sm-disable
export WAYLAND_DISPLAY=qwk-test
start_service wayland_ready weston -B headless --renderer=pixman --idle-time=0 --socket="$WAYLAND_DISPLAY"
for scale in 1 1.5; do
    QT_SCALE_FACTOR=$scale QT_QPA_PLATFORM=xcb QWK_EXPECT_BACKEND=x11 timeout 20 "$1"
    QT_SCALE_FACTOR=$scale QT_QPA_PLATFORM=wayland QWK_EXPECT_BACKEND=wayland timeout 20 "$1"
done
