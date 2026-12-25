# Typing-Aware AML · local trial

Use ZMK v0.3.0 at the revision in PROVENANCE.md. Supply this directory as
one entry in the quoted semicolon-separated CMake ZMK_EXTRA_MODULES list.
Enable CONFIG_ZMK_POINTING=y. Choose a non-base layer that already exists.
Include the preset at the top level of your central keymap or overlay.

```dts
#include <input/typing-aware-aml.dtsi>
&typing_aware_aml { layer = <1>; };
```

Append <&typing_aware_aml> to the existing input-processors list after
cursor transforms. Remove any other automatic layer owner. For a wheel
override that bypasses the parent, append this instance after the wheel
mapper. Include it once on the button path as well. See checks/base.overlay
for built-in mouse behaviors. The split peripheral does no tracking.

Default distance is 48 relative units within 100 ms. Set start-counts,
window-ms, guard-ms (50) and timeout-ms (30000) on the node. Accumulate
signed displacement until a synchronized X or Y event. End each XY frame
with sync on an axis. Use one pointer stream and one producer per button
index (0 through 4). Buttons pause expiry. Wheel and button events can
refresh a session but cannot start one.

The preset opts into exit-alpha, exit-number-row, exit-keypad,
exit-arrows and exit-language (unmodified LANG1 through LANG5).
Remove the last group with `&typing_aware_aml { /delete-property/ exit-language; };`.
Group settings take precedence over exit-symbols even when disabled.
Layer-tap and mod-tap outputs lack the original slot identity and are excluded.
Use /delete-property/ to drop a group. See checks/alternate.overlay for
plain extra keyboard usages. Only letters and arrows accept Shift. Only
direct &kp slots qualify. A mouse binding stays a mouse binding.

GNU ld wraps zmk_behavior_invoke_binding for source identity and
zmk_keymap_layer_activate for manual takeover even when no event is sent.
This depends on stock layer snapshots, slot addresses and cross-object
calls. Avoid additional wrappers, LTO, custom layer mutation and live map
edits while keys are held. Use threaded input. Layer listeners should not
block on the input queue. Runtime layout changes, multiple pointers,
hardware, other revisions and radio behavior remain unverified.

From a configured west workspace with a fresh trial-* output path:

```sh
export ZMK_APP="$PWD/zmk/app"
M="$PWD/zmk-typing-aware-aml"
"$M/checks/host.sh"
"$M/checks/firmware.sh" base
"$M/checks/firmware.sh" alternate
"$M/checks/firmware.sh" bad  # expected layer assertion
```

These are compile fixtures for Corne left on nice_nano_v2. Do not flash.
The host rig needs a GNU C compiler, UBSan and POSIX threads on Linux.
