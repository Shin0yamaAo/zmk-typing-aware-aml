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
cc -std=gnu11 -fsanitize=undefined -fno-sanitize-recover=undefined -pthread \
    -Icore -I"$work" checks/rig.c core/model.c -o "$work/rig"
"$work/rig"
