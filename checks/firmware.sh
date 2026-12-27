#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
here=$(realpath "$(dirname "$0")")
case "$1" in base|alternate|bad|standalone|indirect|peripheral) ;; *) exit 2;; esac
shield=corne_left
if [ "$1" = peripheral ]; then shield=corne_right; fi
overlay=$1
if [ "$1" = standalone ]; then shield=reviung41; overlay=base; fi
west build -s "${ZMK_APP:?set ZMK_APP to the pinned app directory}" -b nice_nano_v2 \
  -d "trial-$1" -- -DZMK_EXTRA_MODULES="$(dirname "$here")" \
  -DEXTRA_DTC_OVERLAY_FILE="$here/$overlay.overlay" -DCONFIG_ZMK_POINTING=y -DSHIELD="$shield"
