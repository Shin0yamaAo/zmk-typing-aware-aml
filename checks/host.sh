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
