#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# Supply the kernel and firmware boundary in rig.c, compiling our actual port.
for h in $(sed -n 's/^#include <\(.*\)>/\1/p' port/*.c port/*.h); do
    mkdir -p "$work/$(dirname "$h")"
    touch "$work/$h"
done
for enabled in 1 0; do
    for master in 1 0; do
        for indirect in 1 0; do
            cc -std=gnu11 -fsanitize=undefined -fno-sanitize-recover=undefined -pthread \
                -Dcfg_exit_language=$master -Dcfg_exit_language_indirect=$indirect \
                -Dcfg_extend_on_mouse_layer_key=$enabled -Icore -I"$work" \
                checks/rig.c core/model.c -o "$work/rig"
            "$work/rig"
        done
    done
done
for opts in "-DTAA_TIMEOUT_MS=0 -Dcfg_motion_threshold_counts=0" "-DTAA_TIMEOUT_MS=0 -DTAA_EXIT_MODE_KEYCODE=0" \
            "-Dscope=1 -Dcfg_drag_hold=0" "-Dscope=1 -Dcfg_motion_threshold_counts=0" "-DTAA_EXIT_MODE_KEYCODE=0 -Dcfg_motion_threshold_counts=0"; do
    cc -std=gnu11 -fsanitize=undefined -fno-sanitize-recover=undefined -pthread \
       -DOPTIONS_ONLY -DTAA_EXIT_MODE_POSITION=1 $opts -Icore -I"$work" checks/rig.c core/model.c -o "$work/rig"
    "$work/rig"
done
for guard in 0 50; do
    for distance in 0 48; do
        cc -std=gnu11 -fsanitize=undefined -fno-sanitize-recover=undefined -pthread \
           -DTAA_EXIT_MODE_POSITION=1 -DTAA_EXIT_MODE_KEYCODE=0 -Dcfg_motion_threshold_counts=$distance -Dcfg_key_press_guard_ms=$guard \
           -Icore -I"$work" checks/boundary.c core/model.c -o "$work/boundary"
        "$work/boundary"
    done
done
for guard in 0 50; do
    for idle in 0 30000; do
        for drag in 0 1; do
            cc -std=gnu11 -fsanitize=undefined -fno-sanitize-recover=undefined -pthread \
               -Dcfg_key_press_guard_ms=$guard -DTAA_TIMEOUT_MS=$idle -Dcfg_drag_hold=$drag \
               -Icore -I"$work" checks/reports.c core/model.c -o "$work/reports"
            "$work/reports"
        done
    done
done
