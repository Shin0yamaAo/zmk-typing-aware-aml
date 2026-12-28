# How Typing-Aware AML works and how to make changes

[日本語で読む (Japanese)](DEVELOPMENT.ja.md) · [English README](README.md) · [Sources and licenses](PROVENANCE.md)

Suppose you're using the default keycode mode and you've assigned J to left-click on the mouse layer. Here, `&trans` lets A keep its usual binding from a lower layer, so the key still types A. You can press A and then immediately press J to type both letters. The key is to **turn off the automatically activated mouse layer after ZMK chooses the binding for A and before it chooses the binding for the next key**. If you press J first, you still get a left click.

I drew on my experience with QMK's built-in Auto Mouse Layer (AML) to keep AML active while you use the mouse and let you exit as soon as you start typing. By default, Typing-Aware AML uses the keycode to decide whether to exit. That way, even on a non-QWERTY layout, you don't have to list the physical positions of your exit keys.

For setup and adjustments, see [Getting started in the README](README.md#getting-started). This guide explains how the module works, where to start reading the code, and how to check your changes.

## Where to start in the source code

| File | What it does |
| --- | --- |
| [port/listener.c](port/listener.c) | `taa_handle_input_event()` reads relative pointer movement (X and Y), wheel input, and button events. It passes each input event on unchanged. |
| [core/model.h](core/model.h) and [core/model.c](core/model.c) | `taa_advance()` uses keyboard and mouse input and the passage of time to decide on the next state and action. In keycode mode, `taa_is_exit_keycode()` checks whether a key should exit AML. |
| [port/controller.c](port/controller.c) | `taa_handle_sample()` switches layers and schedules timers. This file also contains the code that checks bindings against the keymap. |
| [port/position.c](port/position.c) | In position mode, this file checks which key position you pressed before ZMK chooses a binding. |
| [port/wiring.h](port/wiring.h) and [CMakeLists.txt](CMakeLists.txt) | You can enable only one AML configuration node. It holds settings such as activation sensitivity and exit conditions. Enabling more than one causes the build to fail with `Typing-Aware AML: enable only one independent detector`. On a split keyboard, only the central half includes the state management and key handling code. |
| [port/configure.py](port/configure.py) | At build time, this script checks input listeners and their child nodes. At least one enabled input listener must reference the AML node. If you use it on multiple input paths, reference the same node with the same two arguments on every path. |

For example, in `<&zip_typing_aware_aml 1 30000>`, `1` is the mouse layer number and `30000` is the timeout in milliseconds. Supply both arguments when you add the input processor. Choose an existing layer in your keymap with a number greater than zero. I recommend a timeout of 30 seconds.

## From pointer movement to activation

AML moves between three states as it waits for movement, activates the mouse layer, and eventually turns it off.

- `TAA_PHASE_MONITORING` — With the default settings, the module measures pointer movement and waits for it to meet the activation threshold.
- `TAA_PHASE_ACTIVATION_PENDING` — The activation conditions are met. The module schedules a task (a work item) to turn on the mouse layer.
- `TAA_PHASE_AUTO_OWNED` — The module takes responsibility for keeping the mouse layer active and turning it off automatically.

A keypress or a manual layer change can still cancel activation after the module schedules the work item but before it runs.

### How the module decides when to activate AML

**Measurement window**

When pointer movement arrives, `motion_threshold_reached()` measures how far the pointer moves over a short period. I'll call this period the measurement window.

Use `motion-window-ms` to set the length of the window. By default, the module adds up the movement it receives over the 100 ms starting with the first nonzero movement. Movement that arrives exactly 100 ms later belongs to the next window. Further input doesn't extend the current window.

If X or Y input comes from a different input listener, the module also resets the running totals.

**Distance used for activation**

The module uses the movement values it receives, in counts, to calculate the straight-line distance from the starting point. The module doesn't measure how many pixels the pointer travels on screen.

You can set the distance needed to activate AML with `motion-threshold-counts`.

The module adds up horizontal (X) and vertical (Y) movement separately, keeping the sign of each value to account for direction.

For example, moving 30 counts to the right and 20 to the left gives a net movement of 10 counts to the right, even though the total travel was 50 counts. If the X total is 30 and the Y total is 40, the straight-line distance is 50.

The module checks whether the distance reaches or exceeds the threshold (`motion-threshold-counts`) without calculating a square root. It uses this comparison.

```text
(total X)² + (total Y)² ≧ threshold²
```

The default threshold is 48, so a distance of 50 meets the activation condition.

If you set the threshold to 0, the module skips the measurement window and the distance calculation. It checks whether a group of input events contains any nonzero X or Y movement. The guard interval after a keypress still applies.

**When to check the distance**

Even when you move the pointer diagonally, X and Y movement can arrive as separate events. To avoid checking too early, the module waits for the synchronization flag (`sync`) that marks the end of a group of events, called a report.

For example, suppose the module receives 30 counts of X movement followed by 40 counts of Y movement within the same window. If the Y event carries the sync flag, the distance calculation includes both values.

Even if the Y value is 0, the sync flag tells the module to include the X movement it has already received. A series of zero values alone won't start a measurement window.

If you're writing a driver, set `sync` on the last event in each report.

For example, if a wheel or button event from the same listener follows the X event and carries the sync flag, the module checks the movement then. If an event arrives from a different listener, the module discards any movement still waiting for sync. With a positive threshold, if the distance at sync is below the threshold, the module carries the totals over to the next report from the same listener within the same measurement window.

### Where to put AML in the input processing sequence

By default (`activation-scope = "motion";`), Typing-Aware AML uses pointer movement to decide when to activate.

With `activation-scope = "all";`, events other than X and Y can also activate AML or extend the timeout. This includes wheel events with a value of 0. The movement threshold setting still applies to X and Y.

The module uses the movement values it receives, so the order of the input processors can affect how easily AML activates.

- Sensitivity scaling → AML. The module sees the scaled values. Increasing sensitivity makes AML easier to activate.
- AML → sensitivity scaling. The module sees the original values. Changing sensitivity has no effect on how easily AML activates.

If you rotate the coordinates before AML, the module uses the rotated X and Y values.

**Using a scroll layer**

With the default settings, what happens when you scroll depends on whether AML is active.

- If AML is off, scrolling alone won't activate it, so you can keep typing normally.
- If AML is active, scrolling counts as mouse activity and extends the timeout.

This assumes that the scroll layer and any other active layers leave your usual letter bindings in place.

For example, if you pause while typing just to scroll, you can still type J, K, and L even if you've assigned those keys to mouse buttons on the mouse layer.

To get the same result when you use a trackball for scrolling, convert the ball's X and Y movement into scroll events before passing them to AML.

- Ball movement → convert to scrolling → AML. The module sees scrolling.
- Ball movement → AML → convert to scrolling. The module sees pointer movement and may activate AML unexpectedly.

**Using different input processors on different layers**

ZMK lets you change how input is processed depending on the active layer. For example, you can use the ball to move the pointer normally and to scroll only when the scroll layer is active.

Think of the usual input settings as the parent node and the scroll layer settings as a child node. In stock ZMK, the [input listener](https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/pointing/input_listener.c#L204-L234) receives events and sends them through the input processors. It applies the settings of a matching child node before those of the parent.

The `process-next` property determines whether processing continues after that child node.

- Without `process-next`, processing stops after the child node.
- With `process-next`, processing continues. ZMK checks for other matching child nodes. If processing doesn't stop along the way, the input reaches the parent node.

For example, if processing ends at the scroll layer's child node, add AML there. Adding it only to the parent would leave AML unable to see that input.

If you want scrolling or button activity to keep AML active, make sure those events reach AML too. When both child and parent nodes process input, take care that **each input event passes through the same AML node only once**.

> **How I arrange sensitivity scaling and AML**
>
> In several publicly available ZMK keyboard configurations I've looked at, the sensitivity scaler comes before AML.
>
> I put my usual sensitivity scaling before AML and the temporary speed boost after it. That way, changing the multiplier for the speed boost doesn't change how easily AML activates.

## Keypresses and timeouts

The module helps prevent accidental activation while you're typing and keeps AML active for as long as you need it while using the mouse.

It does this by briefly blocking activation or updating the timeout, depending on the keyboard or mouse input it receives.

**Blocking activation after a keypress**

This guard helps prevent AML from turning on if you accidentally touch the trackball while typing.

When the module receives a keycode press event (`zmk_keycode_state_changed`), it blocks activation for a short interval, 50 ms by default.

The guard also applies to modifiers such as Shift, whether or not they're exit keys. This helps prevent AML from activating partway through a keyboard shortcut.

If the guard interval (`key-press-guard-ms`) is greater than 0, the module also clears any movement it was measuring before activation and cancels any pending activation.

Setting the interval to 0 disables the guard. An exit key will still cancel pending activation.

Keystrokes from macros also trigger the guard if they generate the same press event.

Blocking activation after a keypress and turning off an already active mouse layer are separate decisions.

**Timeout during mouse use**

For this example, let's use the default settings and set the timeout to 30 seconds. While activation is pending or AML is active, each of the following resets the timeout.

- Nonzero pointer movement along X or Y
- Nonzero vertical or horizontal scrolling
- Pressing or releasing a mouse button

In this example, each mouse action starts a fresh 30-second countdown. To let you keep typing normally, scrolling and button presses alone won't activate AML. Once AML is active, they count as mouse activity and extend the timeout. Movement events with only zero values don't extend the timeout on their own.

If you set the second argument to 0, AML still activates when the activation conditions are met. It won't time out, so there's no timer for mouse actions or keypresses to extend.

A timeout of 0 requires a way to exit using a key. In keycode mode, enable at least one group or add a valid keycode that belongs to no group. In position mode, exclude at least one position and leave at least one position available to exit AML. Check your own layout to make sure you can actually press an exit key.

If you select keycode or position mode but have no effective exit keys, a timeout of 0 causes a build error and a positive timeout produces a warning. To use only the timeout, select `exit-mode = "none";` and set a positive timeout. This won't produce a warning.

**Extending the timeout with keys on the mouse layer**

You can keep AML active without moving the pointer by repeatedly using actions on the mouse layer, such as Back, Forward, or a macro that switches browser tabs.

The preset enables `extend-on-mouse-layer-key`. When AML has turned on the mouse layer and you press a key assigned directly to it, the timer restarts from the time of the press if ZMK accepts the action. This includes shortcuts and macros.

For example, suppose you press the Forward key on the mouse layer 20 seconds after AML activates. A new 30-second countdown starts at that point. The following actions don't count toward this extension.

- Actions inherited from another layer through `&trans` and actions assigned to other layers
- `&none` (a key that does nothing) and actions ZMK didn't accept
- Keystrokes generated within a macro or another behavior, key releases, and key repeats generated by the operating system

An exit key takes priority and turns AML off. This extension doesn't apply before AML activates or when you turn on the mouse layer manually.

Each press resets the timer only once. Keeping the key held down doesn't keep extending the timeout. Holding a mouse button works differently.

To turn off this feature, see [Disable timeout extensions from mouse layer keys](README.md#disable-timeout-extensions-from-mouse-layer-keys) in the README.

**Timeout during a drag**

The module tracks which mouse buttons are down so that AML won't time out in the middle of a drag, for example while you're moving a file.

The preset enables `drag-hold`. For each input listener, the module records presses and releases separately for each button from `INPUT_BTN_0` through `INPUT_BTN_4`. When the sync flag arrives, it updates the number of outstanding presses for each button. AML won't time out while any button is down. The full countdown restarts when the module receives the sync flag for the report in which the last button is released.

Within one report, multiple press events for the same button, such as the left button, count as one press. The same applies to releases. The module applies presses first, then releases. If it records two presses in separate reports, it keeps AML active until both have been released.

An exit key can still turn off a mouse layer that AML activated, even during a drag.

For accurate tracking, make sure each button press and its release reach AML through the same input path. If multiple input listeners use the same button number, a release on one listener won't reduce the press count on another.

If a release or sync event never arrives, the module may continue to treat the button as held. See [Troubleshooting](README.md#troubleshooting) in the README for recovery steps.

**When input arrives close to the timeout**

If you move the ball or press a key to switch tabs just before the timeout, the module may be processing the timeout and the extension at nearly the same time.

Three safeguards handle this overlap.

**1. Check again just before turning off the layer**

During a 30-second countdown, mouse activity can restart the timer, or you might start dragging. Before turning off the layer, the module checks whether it should still do so.

It turns the layer off only if the current time is at or past the deadline and `drag-hold` isn't keeping the layer active.

If you disable `drag-hold` and set a positive timeout, AML can time out even while you're holding a mouse button.

**2. Always use the latest state**

If typing or a manual action turns off AML before the timeout, the previous countdown no longer applies.

The state can change even while ZMK is switching layers. Once the switch finishes, the module uses the resulting state to decide whether it needs to schedule another timer.

**3. Keep an earlier keypress from extending a later activation**

Suppose AML turns off and then activates again. A keypress from the previous activation, such as a tab switch, might finish processing late. Its timeout extension can't change the new countdown or turn AML back on after it has turned off.

Input handling and timer processing use the same mutex to keep the state consistent. A mutex prevents two operations from changing the same information at the same time.

This module is designed for one pointing device. Process input in a thread. While handling a layer change notification, avoid waiting for the input queue to drain. The queue holds input events that are waiting to be processed.

## Preserving the first keystroke and manual layer changes

Two things matter here. You should be able to type the first letter as AML turns off, and a mouse layer you turned on manually should stay under your control.

Use `exit-mode` to choose either keycode mode (`"keycode"`, the default) or position mode (`"position"`). Select `"none"` to disable key-based exit. In all three cases, the module leaves a manually activated mouse layer alone.

To preserve the first keystroke and respect manual layer changes, the module uses the `--wrap` option in the GNU linker (GNU ld) to work with [the way stock ZMK handles keys](https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/keymap.c#L688-L739). This lets the module run its own code when a particular function is called, without editing ZMK's source.

The module wraps the following two functions in every exit mode.

**`zmk_behavior_invoke_binding` checks the first keystroke and timeout extensions**

In keycode mode, pressing an exit key such as A while the mouse layer is active should type A exactly once.

First, the module looks up the binding in the keymap using the layer ID and position from the keypress. It can check positions from 0 through 255 that exist in the keymap. Matching keycodes alone aren't enough. The binding ZMK passed in must be the very same binding in memory as the one in the keymap. For keycode-based exit, the module normally checks that the key resolves to a direct `&kp` binding. A key that inherits such a binding from another layer through `&trans` can also exit AML.

By default, language keys (LANG1 through LANG5) are an exception. A tap or a macro that invokes `&kp` internally can also trigger an exit with one of these keycodes. In this case, the binding doesn't need to have the same address as the one in the keymap.

When a key meets the exit conditions, the module takes these steps.

1. Copy the current binding.
2. Turn off the mouse layer it activated automatically.
3. Use the copy to pass the original keypress to ZMK exactly once.

The copy preserves the original binding across the layer change, so the first letter still appears. ZMK handles the key release as usual.

**Checking whether a mouse layer key extends the timeout**

The module checks the binding against the keymap for timeout extensions too. An extension requires a key assigned directly to the target mouse layer. A binding created inside a macro or another behavior doesn't qualify.

If the key doesn't trigger an exit and meets the conditions for an extension, the module proceeds as follows.

1. `taa_begin_mouse_layer_press()` records the ID of the current automatic activation (`lease_id`) and the time when the module started handling the press.
2. With the mutex released, the module runs the original action once. A return value of 0 means ZMK accepted it.
3. `taa_accept_mouse_layer_press()` checks that the layer is still active under the module's control and that the activation ID still matches. It adds the timeout in milliseconds from the second argument to the recorded time. It updates the deadline only if the result is later than the current deadline.

The module excludes `&none` in advance because it does nothing even though it returns 0. The return value tells the module whether ZMK accepted the action. It can't tell whether a shortcut actually worked on your computer.

While the original action is running, AML may turn off or you may change layers manually. Checking the activation ID before and after the action prevents a late extension from bringing back a layer that has already turned off. The module uses these two helper functions internally, and custom key handling code can use them too. See [core/taa_activity.h](core/taa_activity.h).

**`zmk_keymap_layer_activate` protects manual layer changes**

Suppose AML turns on the mouse layer and then you activate that same layer manually. You'd expect your manual action to take priority even when the timer expires.

Activating an already active layer again, for example with `&mo`, may produce no layer state change notification in ZMK.

As soon as the module sees an external request to activate the target layer, it gives up the right to turn that layer off automatically. If something else turns the layer off, the module also resets its automatic activation state.

**Preserving the first keystroke in position mode**

To switch to position mode, see the [example in the README](README.md#customize-which-keys-exit-aml). For details on specifying `excluded-positions`, see [ZMK's documentation for the built-in Temporary Layer Input Processor](https://v0-3-branch.zmk.dev/docs/keymaps/input-processors/temp-layer#user-properties).

In position mode, Typing-Aware AML uses `--wrap` in `port/position.c` to turn off the automatically activated layer before ZMK chooses a binding for an exit key. It also waits until ZMK finishes handling that press before allowing AML to activate again. This helps prevent an unintended click while the keypress is being processed.

**How the module identifies exit keys in keycode mode**

The module checks which key you pressed and which modifiers apply. The character you see on screen doesn't determine whether AML turns off. For example, pressing a key together with Ctrl is a different action even if the keycode itself is the same.

The module identifies each key by its HID keyboard usage ID, a number assigned to the key. It combines modifiers in the keyboard report sent to the computer, modifiers explicitly held down, and modifiers encoded in the keycode itself.

- Letters and arrow keys can exit AML with or without Shift.
- Number row digits, numeric keypad digits, language keys (`exit-language` covers LANG1 through LANG5, 0x90 through 0x94), and additional keycodes can exit AML only if no modifiers apply when ZMK processes the keycode press.
- Any combination that includes Ctrl, Alt, or GUI is excluded.

In some configurations, such as Lazy Sticky Key, a modifier may take effect after the exit check. In that case, a modified LANG keypress may still exit AML.

I want you to be able to start typing naturally without having to remember which letters turn AML off. To keep the settings simple, you can enable or disable letters, digits, and similar keys as groups.

For a key that belongs to a group, the group setting takes priority over `exit-extra-keycodes`. For example, if you disable the letter group and then add A alone to `exit-extra-keycodes`, A still won't exit AML.

A macro, combo, layer-tap, or mod-tap can send the same keycode as a key assigned directly in the keymap. The module distinguishes between those two sources.

The preset enables `exit-language-indirect`. This lets unmodified LANG1 through LANG5 exit AML when sent through ZMK's standard key press behavior (`&kp`), even without a direct assignment in the keymap.

For example, when you [tap a hold-tap key](https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/behaviors/behavior_hold_tap.c#L418-L430), ZMK creates a separate binding internally. With `&lt 3 LANG1`, tapping the key exits AML when the tap sends LANG1. Holding it to switch layers doesn't trigger this exit.

If you disable `exit-language-indirect` but leave `exit-language` enabled, only directly assigned LANG keys can exit AML. Disabling `exit-language` excludes both direct and indirect LANG input.

If a macro delays sending a LANG keycode, the exit applies to the automatic activation in effect when the macro actually sends it. This can be a different activation from the one in effect when you started the macro. LANG input from a custom driver that bypasses ZMK's standard key press behavior doesn't qualify.

**Updating ZMK or combining modules**

This approach depends on how ZMK calls its internal functions and where key bindings reside in memory.

Check that the module still works as expected in the following situations.

- You use link-time optimization (LTO).
- Another module adds its own processing before or after the same functions.
- You use custom code to change layers.
- You change bindings in the keymap while a key is held down.

After a ZMK update, recheck the linked firmware and the order in which ZMK handles keypresses.

In position mode, also check the four functions whose names start with `zmk_event_manager_` (`raise`, `raise_at`, `raise_after`, and `release`). For each press that triggers an exit, make sure calls to `taa_begin_position_dispatch()` and `taa_end_position_dispatch()` form a pair around the handling of the press event.

## Checking your changes

After changing the module, first run the simulations to check that it behaves as expected. Then make sure it builds with ZMK.

**Running the checks**

Set up your west dependencies and build environment for ZMK v0.3.0 as listed in the [source record](PROVENANCE.md). This example assumes you're in the root of a workspace containing `zmk` and `zmk-typing-aware-aml` and that the `trial-*` output directories don't exist yet.

The last command uses the `bad` configuration and should fail with the layer error shown in the table below.

```sh
export ZMK_APP="$PWD/zmk/app"
M="$PWD/zmk-typing-aware-aml"
"$M/checks/host.sh"
"$M/checks/firmware.sh" base
"$M/checks/firmware.sh" alternate
"$M/checks/firmware.sh" standalone
"$M/checks/firmware.sh" indirect
"$M/checks/firmware.sh" peripheral
"$M/checks/firmware.sh" bad
```

Here's what each check covers.

| Check | What it verifies |
| --- | --- |
| `host.sh` | Runs simulations on the host to check movement calculations, modifiers, the first keystroke, dragging, and manual actions that coincide with a timeout. It also checks mouse layer key extensions with the feature on and off, exit priority, keypresses near the deadline, and direct and indirect LANG input with the relevant settings enabled and disabled. It uses the GNU C compiler, UBSan, and POSIX threads on Linux. |
| `base` | Checks that the firmware builds for the left half of a Corne with a nice_nano_v2 controller. |
| `alternate` | Builds for the same hardware as `base` with a different mouse layer and exit settings, and with timeout extensions from mouse layer keys disabled. |
| `standalone` | Checks that the firmware builds for a standalone Reviung41 with a nice_nano_v2 controller. |
| `indirect` | Checks that the firmware builds with a configuration that includes indirect LANG input. |
| `peripheral` | Checks that the firmware builds for the right half of a Corne with a nice_nano_v2 controller, acting as the peripheral half of the split keyboard. |
| `bad` | Deliberately sets the mouse layer to 0. The expected result is a build failure with `Typing-Aware AML: set layer to 1..2`. The upper limit depends on the keymap. |

I also verified a sixth configuration in a separate build for the left half of a Corne with position mode enabled.

The `base`, `alternate`, `standalone`, `indirect`, and `peripheral` builds are for compile checks only. **Do not flash them to your keyboard.**

Use `checks/matrix.py` to check combinations of settings. In the stock ZMK simulator (`native_posix_64`), `checks/dispatch.py` and `checks/interleave.py` check the order of key processing. `checks/reports.py` and `checks/button_frames.py` check how movement and button events are synchronized.

Use the `ZMK_APP` and `M` values from the example above. Create a separate empty directory for each test inside your west workspace. Run each script from its own directory, for example with `python "$M/checks/dispatch.py"`.

**What I've tested**

With stock ZMK v0.3.0, I built six basic configurations across the Corne and Reviung41 using standard mouse keys. I also ran simulations on the host and in the stock ZMK simulator.

I also built firmware for both halves of roBa, moNa2 v2 (before the move to DYA Studio), and torabo-tsuki LP, using configurations based on their published firmware with Typing-Aware AML v0.1.0. Host simulations used representative input events from each configuration. These three keyboards have not been tested on hardware.

On ZEN hardware, I verified that keypresses can exit AML, mouse activity keeps it active, it stays active during a drag, and it turns off when the timeout expires.

I haven't tested stock ZMK on hardware, long-term use, or other versions of ZMK.

For details, see [Compatibility and testing](README.md#compatibility-and-testing) in the README.
