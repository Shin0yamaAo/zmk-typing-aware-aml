#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
here=$(realpath "$(dirname "$0")")
case "$1" in base|alternate|bad) ;; *) exit 2;; esac
west build -s "${ZMK_APP:?set ZMK_APP to the pinned app directory}" -b nice_nano_v2 \
  -d "trial-$1" -- -DZMK_EXTRA_MODULES="$(dirname "$here")" \
  -DEXTRA_DTC_OVERLAY_FILE="$here/$1.overlay" -DCONFIG_ZMK_POINTING=y -DSHIELD=corne_left
