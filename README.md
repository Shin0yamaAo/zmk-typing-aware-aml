# Typing-Aware AML

[日本語で読む (Japanese)](README.ja.md)

- You move the pointer, start typing, and accidentally trigger a mouse click.
- You think the mouse layer has timed out, only to find that it's still active when you press a key.

Typing-Aware AML is a ZMK module that helps reduce accidental clicks when using an Auto Mouse Layer (AML). It makes it easier to go back to typing after using your pointing device.

I based the design on ZMK's built-in Temporary Layer Input Processor. I also drew on what I like about using QMK's Auto Mouse Layer and added features I find useful every day.

When AML turns on the mouse layer, certain keys called *exit keys* turn it off again. If the first letter you type is an exit key, that letter still appears. You can usually start typing right away, without waiting for the timeout or pressing a layer-switching key.

Why “usually”? If your first key is mapped to a mouse button, like J, K, or L in the example below, it still clicks.

By default, Typing-Aware AML identifies exit keys by their keycodes, so you don't need to specify their physical positions even on non-QWERTY layouts.

Since you can exit AML just by typing, I recommend a fairly long timeout of **30 seconds**. That way, you can keep using your pointing device without the layer turning off too soon.

By default, pressing a key for a shortcut or macro assigned directly to the mouse layer also extends the timeout.

**While AML is active, keys assigned to mouse buttons, shortcuts, or macros on the mouse layer perform those actions instead of typing their usual characters.**

Suppose J, K, and L are assigned to the left, middle, and right mouse buttons on your mouse layer. Here's what happens if you start typing with AML active and the default exit settings. Assume the clicks don't change the text, switch to another field, or move the text cursor.

- With `apple`, pressing A exits AML, and you get the whole word.
- With `keyboard`, K triggers a middle click. The next key, E, exits AML, and you get `eyboard`.
- With `jump`, J triggers a left click. The next key, U, exits AML, and you get `ump`.

If you want to start typing with a key assigned to a mouse button, shortcut, or macro, you need to exit AML first.

One option is to press a language key before J, K, or L. By default, unmodified `LANG1` through `LANG5` exit AML. On a Japanese keyboard, for example, you can use Eisu (英数), Kana (かな), or Zenkaku/Hankaku (全角／半角) **if the key you press is mapped to one of those LANG keycodes**.

You can also press an arrow key first. Arrow keys exit AML by default and still perform their usual action, so watch where the text cursor ends up. For details, see [Customize which keys exit AML](#customize-which-keys-exit-aml).

I recommend using the mouse layer for actions related to pointing, such as clicking and switching browser tabs. Consider which keys you also need for typing.

> **How I set up my keymap**
>
> To keep as many letter keys available for typing as possible, I use just J, K, and L for clicks, vertical and horizontal scrolling, and faster pointer movement. I get several actions out of these three keys by pressing them together or holding them down.
>
> I use the comma/less-than key (`,` / `<`) and the period/greater-than key (`.` / `>`) to switch browser tabs. I also use punctuation keys for the Close shortcut and for opening File Explorer on Windows. These bindings are part of my own keymap.

## Getting started

If you already use ZMK's built-in AML, replace your existing AML input processor (the part that handles pointing device input) with Typing-Aware AML. Try the included settings first, then adjust them as needed.

### Before you start

- Back up your current configuration and firmware.
- Make sure your pointing device works.
- Set up a mouse layer with mouse button bindings, separate from layer 0. The examples in this README use layer 1.
- This module expects relative pointer movement (X and Y) from a device such as a trackball.
- I developed and tested this module against ZMK v0.3.0. I haven't tested other versions of stock ZMK.

On a split keyboard, configure the input paths on the central half (the half that collects input from both sides).

If both halves share a `.keymap` and a listener exists on only one side, put that listener's configuration in the central half's `.overlay` file. For the standard mouse key listeners (`&mkp_input_listener` and `&msc_input_listener`), you should normally put the configuration in your `.keymap` after `#include <behaviors.dtsi>`.

If pointing is disabled, add `CONFIG_ZMK_POINTING=y` to your `.conf` file.

See [Compatibility and testing](#compatibility-and-testing) for details on stock ZMK and a split keyboard with a PMW3610 sensor.

### 1. Add the module

The `revision` below pins the module to the commit I tested.

Add this entry to `manifest.projects` in `config/west.yml`, matching the indentation of the other entries under `projects:`.

```yaml
- name: zmk-typing-aware-aml
  url: https://github.com/Shin0yamaAo/zmk-typing-aware-aml
  revision: "7349379aa5bc2b204cca0222874f67642ae4f85d"
```

### 2. Load the default settings

Add the following to your `.keymap` or `.overlay` file, outside the keymap definition block.

```dts
#include <input/typing-aware-aml.dtsi>
```

You'll specify the mouse layer number and timeout in the next step.

### 3. Add AML to your input processing

**3-A. If you already use AML**

Replace only the AML entry in your existing `input-processors` list.

**Before**

```dts
<&zip_temp_layer 1 2000>
```

**After**

```dts
<&zip_typing_aware_aml 1 30000>
```

These snippets show just part of the configuration. Keep the other processors and the commas that separate them. The layer number and timeout follow the same format as in ZMK's built-in AML. I recommend starting with `30000` (30 seconds). I'll explain why in the settings section.

Remove any other processors that automatically control the same layer, including those on other input paths. If your keyboard has its own AML implementation, it may need extra integration work.

**3-B. If you're new to AML**

Add `<&zip_typing_aware_aml 1 30000>` to your pointing device's input processing. Here's an example with no other processors.

```dts
&trackpad_listener { input-processors = <&zip_typing_aware_aml 1 30000>; };
```

Replace `trackpad_listener` with the name of your keyboard's input listener. Keep any existing processors, such as coordinate transforms and sensitivity scaling, and choose where to insert Typing-Aware AML to suit your setup.

**If you want clicks and drags to keep AML active**, check the mouse button input path whether you followed 3-A or 3-B. For example, if you use `&mkp`, configure `&mkp_input_listener` as well as the regular pointer listener.

For scrolling and mouse button examples, see [Using AML with other input processors](#using-aml-with-other-input-processors).

### 4. Build your firmware

If you build locally, run `west update` first. Then build and flash your firmware as usual.

## Testing it out

These steps assume the included settings and the recommended 30-second timeout. If you changed any settings, check that the behavior matches your configuration.

Open a new document in a text editor and try these steps.

1. Move your pointing device (for example, roll the trackball) to activate AML.
2. Check that you can click on the mouse layer, then place the text cursor where you want to type.
3. Press a key that still types a letter on the mouse layer, such as A.
4. Check that the first letter appears exactly once. Then press a key assigned to a mouse button, such as J, and check that it now types its letter.
5. Activate AML again. Drag for longer than the timeout and check that the mouse layer stays active. Release the button, wait for the full timeout without doing anything, and check that you can type normally again.

If that works, you're all set. Otherwise, see [Troubleshooting](#troubleshooting).

## Default settings

To fine-tune how AML feels, see [Start with these two settings](#start-with-these-two-settings).

You must supply two arguments each time you reference the input processor. **Neither has a default value.**

| Argument | What it controls | Value to use |
| --- | --- | --- |
| First | Mouse layer number | 1 (example) |
| Second | Timeout in milliseconds from the last mouse action or other activity that resets the timer | 30000 (30 seconds, recommended) |

The included preset (`typing-aware-aml.dtsi`) gives you the following settings.

| Setting | Default | What it does |
| --- | --- | --- |
| `activation-scope` | `motion` | Only pointer movement activates AML. |
| `motion-threshold-counts` | 48 | Sets the movement threshold in counts for activating AML. Lower values make activation easier. |
| `motion-window-ms` | 100 (0.1 seconds) | Sets the time window for measuring movement. |
| `key-press-guard-ms` | 50 (0.05 seconds) | Blocks new activation briefly after a keypress. Set to 0 to disable the guard. |
| `extend-on-mouse-layer-key` | Enabled | Extends the timeout when you press a key assigned directly to the mouse layer. |
| `drag-hold` | Enabled | Prevents AML from timing out while you hold a mouse button. |
| `exit-mode` | `keycode` | Uses keycodes to decide which keys exit AML. |
| `excluded-positions` | Not set | Lists the key positions that won't trigger an exit in position mode, as in ZMK's built-in AML. Ignored in the default keycode mode. |
| `exit-alpha` | Enabled | Letters (A–Z) exit AML with or without Shift. |
| `exit-number-row` | Enabled | Number row digits (0–9) exit AML without modifiers. |
| `exit-keypad-digits` | Enabled | Numeric keypad digits (0–9) exit AML without modifiers. |
| `exit-arrows` | Enabled | Arrow keys (up, down, left, right) exit AML with or without Shift. |
| `exit-language` | Enabled | Language keys (LANG1–LANG5) exit AML without modifiers. |
| `exit-language-indirect` | Enabled | Also allows LANG1–LANG5 sent by taps, macros, and similar behaviors to exit AML. |
| `exit-extra-keycodes` | Not set | Adds individual exit keys such as `/` or `-`. |

For details, see [Customize which keys exit AML](#customize-which-keys-exit-aml).

### During mouse use

Moving the pointer, scrolling, or clicking restarts the timeout. By default, only pointer movement activates AML. Scrolling or clicking alone won't activate it. To let other input such as scrolling and clicks activate AML, set `activation-scope = "all";`.

When AML turns on the mouse layer, pressing a key assigned directly to that layer can also extend the timeout. By default, if ZMK accepts the action, the timer restarts from the moment you pressed the key. Shortcuts and macros count too. For example, you can keep AML active just by switching browser tabs or using Back and Forward.

Each press counts once. Holding the key or sending multiple keystrokes within a macro doesn't repeatedly extend the timeout. Actions assigned to other layers, including those inherited through `&trans`, don't count toward this extension. Neither does `&none` (a key that does nothing). An exit key takes priority and turns AML off.

By default, AML won't time out while you hold a mouse button. The countdown starts over when you release the last button. An exit key can still turn AML off during a drag.

To let AML time out even while you're holding a mouse button, disable `drag-hold`.

```dts
&zip_typing_aware_aml {
    /delete-property/ drag-hold;
};
```

For scrolling and clicks to extend the timeout, [configure their input paths](#using-aml-with-other-input-processors) too.

## Adjusting the settings

The defaults are a good starting point. The best settings for you depend on the size of your trackball, the sensor, and how you use your keyboard.

### Start with these two settings

Try adjusting `motion-threshold-counts` and the timeout (the second argument) first.

I recommend a 30-second timeout because you can exit AML just by typing. A longer timeout helps keep the mouse layer active while you're browsing, and you can still go straight back to typing when you're ready.

Set the timeout to 0 to turn off time-based exit. If you also disable all ways to exit with a key, the build will fail.

| Timeout | Key exit | Result |
| --- | --- | --- |
| Positive | Enabled | Either the timeout or a key can turn AML off. |
| Off (0) | Enabled | Only a key can turn AML off automatically. |
| Positive | Disabled | Only the timeout can turn AML off automatically. |
| Off (0) | Disabled | Build error. |

“Key exit” can use either keycodes or physical key positions. “Enabled” means the build can identify at least one eligible keycode or position in your settings. Whether you can actually press an exit key depends on your keymap.

| What you notice | Setting | Example adjustment |
| --- | --- | --- |
| A light touch on the ball activates AML unintentionally | `motion-threshold-counts` | 48 → 64 |
| You have to move the ball too far to activate AML | `motion-threshold-counts` | 48 → 32 |
| You want AML to time out sooner | Timeout (second argument) | 30000 → 10000 |
| You want AML to stay active longer | Timeout (second argument) | 30000 → 60000 |

Change one setting at a time and rebuild so you can tell which adjustment made a difference. How far you need to roll the ball depends on the sensor and the firmware's sensitivity settings. Changing `motion-threshold-counts` leaves the pointer speed unchanged.

Setting `motion-threshold-counts` to 0 removes the distance requirement. Even slight movement can then activate AML, but pointer movement reports with only zero values won't activate it on their own. The guard after a keypress still applies.

### Example configuration

Set the movement threshold in the `&zip_typing_aware_aml` block. To change the timeout, edit the second argument in the input listener's existing `<&zip_typing_aware_aml 1 30000>` entry.

For example, suppose you want to make AML a little harder to activate and have it time out after 10 seconds. First, raise the threshold.

```dts
&zip_typing_aware_aml {
    motion-threshold-counts = <64>;
};
```

Then update the timeout in the input listener.

```dts
<&zip_typing_aware_aml 1 10000>
```

Settings you leave out keep their default values. I'd leave `motion-window-ms` and `key-press-guard-ms` alone at first. If the threshold and timeout aren't enough, or you want to change which keys exit AML, try the options below.

### Disable timeout extensions from mouse layer keys

With the default activation settings, use this option to limit timeout extensions to pointer movement, scrolling, and mouse button activity.

```dts
&zip_typing_aware_aml {
    /delete-property/ extend-on-mouse-layer-key;
};
```

This leaves the activation and exit conditions unchanged.

### Customize which keys exit AML

Use `exit-mode` to choose how keys exit AML. You can use keycodes (the default) or physical key positions, or turn off key-based exit altogether.

In position mode, use `excluded-positions` to list the key positions that **won't trigger an exit**, just as you would with ZMK's built-in AML. With at least one position listed, pressing a key at any other position exits AML. See ZMK's [Temporary Layer Input Processor](https://v0-3-branch.zmk.dev/docs/keymaps/input-processors/temp-layer#user-properties) documentation.

```dts
&zip_typing_aware_aml {
    exit-mode = "position";
    excluded-positions = <18 19 20>;
};
```

The numbers are examples. Use the actual positions in your layout. If you leave the list empty or omit it, no position will trigger an exit.

To turn off key-based exit, set `exit-mode = "none";`. This requires a positive timeout.

#### Keycode mode

By default, letters, number row digits, numeric keypad digits, language keys (LANG1–LANG5), and arrow keys exit AML. You can customize these groups to suit your typing habits.

#### Disable exit key groups

For example, if you don't want the arrow keys to exit AML, disable `exit-arrows` with `/delete-property/`.

```dts
&zip_typing_aware_aml {
    /delete-property/ exit-arrows;
};
```

`/delete-property/` lets you disable part of the included preset without editing the module itself. You can disable other groups the same way.

| Keys to remove from the exit rules | Add this line |
| --- | --- |
| Letter keys | `/delete-property/ exit-alpha;` |
| Number row digits | `/delete-property/ exit-number-row;` |
| Numeric keypad digits | `/delete-property/ exit-keypad-digits;` |
| Arrow keys | `/delete-property/ exit-arrows;` |
| Language keys | `/delete-property/ exit-language;` |
| Indirect language key input | `/delete-property/ exit-language-indirect;` |

Disabling `exit-language` excludes both directly assigned language keys and LANG input from tap actions, macros, and similar behaviors. If you disable only `exit-language-indirect`, directly assigned LANG keys will still exit AML.

To enable a group again, remove its `/delete-property/` line.

#### Add symbol keys

Symbols don't exit AML by default. You can add individual keys with `exit-extra-keycodes`. For example, if you often start typing with a slash (`/`) or hyphen (`-`) when writing code or entering commands, try this setting.

```dts
#include <dt-bindings/zmk/keys.h>

&zip_typing_aware_aml {
    exit-extra-keycodes = <SLASH MINUS>;
};
```

Separate multiple keycodes with spaces. Use the ZMK keycodes assigned in your keymap. The characters you see on screen may differ. See ZMK's official [List of Keycodes](https://zmk.dev/docs/keymaps/list-of-keycodes) for reference.

#### Language keys

Directly assigned language keys such as `&kp LANG1` and `&kp LANG2` exit AML by default. The group covers LANG1–LANG5 without modifiers. It excludes LANG6–LANG9 and the INT keycodes.

With hold-tap bindings such as `&lt 3 LANG1` and `&mt LCTRL LANG2`, tapping also exits AML if it sends LANG1–LANG5. This also works with macros, combos, and similar behaviors that send these keycodes through ZMK's standard key press behavior (`&kp`).

If you don't want indirect LANG input to exit AML, disable `exit-language-indirect`. For macros, the module checks whether to exit when the macro actually sends the LANG keycode.

#### Combine settings

You can combine several settings. Here's an example with four changes.

- Make AML a little harder to activate.
- Set the timeout to 10 seconds.
- Prevent arrow keys from exiting AML.
- Add `/` and `-` as exit keys.

Start with these settings on the node.

```dts
#include <dt-bindings/zmk/keys.h>

&zip_typing_aware_aml {
    motion-threshold-counts = <64>;
    /delete-property/ exit-arrows;
    exit-extra-keycodes = <SLASH MINUS>;
};
```

Then change the second argument in the input listener to set the timeout.

```dts
<&zip_typing_aware_aml 1 10000>
```

Use your own mouse layer number for the first argument. Settings you leave out keep their default values. After making changes, rebuild and flash your firmware.

#### Notes on exit keys in keycode mode

The module checks the keycode together with any modifiers. A transparent binding (`&trans`) works too, as long as it ultimately resolves to `&kp` with a keycode configured to exit AML.

Even a key configured to exit AML won't do so in the following cases.

- Combinations with Ctrl, Alt, or GUI (Windows/Command).
- Shift with a digit, symbol, or language key.
- Key output from macros or combos, except LANG1–LANG5 when indirect language input is enabled.
- Key output from hold-tap behaviors (such as mod-tap or layer-tap), with the same LANG exception.

In some configurations, such as Lazy Sticky Key, a modifier can take effect after the exit check. In that case, a modified LANG keypress may still exit AML.

For example, Ctrl+A (Select All) normally leaves AML active. This helps prevent shortcuts from turning off the mouse layer unexpectedly.

Use unmodified keyboard keycodes for `exit-extra-keycodes`. Codes that include a modifier, such as `LS(N1)`, and consumer controls such as volume keys aren't supported.

To keep the settings simple, letters, number row digits, numeric keypad digits, arrows, and language keys (LANG1–LANG5) each have a group setting. You can't override that setting for an individual key. For example, disabling `exit-alpha` and adding `A` to `exit-extra-keycodes` won't re-enable A on its own.

Because the module uses HID keycodes, the decision to exit is independent of your operating system's keyboard layout and the state of Num Lock.

The module only turns off a mouse layer it activated automatically. If you activate the layer manually (for example, with `&mo`), typing leaves it active.

## Using AML with other input processors

If you already use coordinate transforms, sensitivity scaling, or a scroll layer, keep those settings and add `<&zip_typing_aware_aml 1 30000>` to your existing input processing.

This example combines sensitivity scaling, a scroll layer, and mouse keys. It multiplies normal pointer movement by 1.5. On layer 4, it converts movement to scrolling, then scales the scroll amount to 1/14 of its original value.

```dts
#include <input/processors.dtsi>

&trackpad_listener {
    input-processors = <&zip_xy_scaler 3 2>,
                       <&zip_typing_aware_aml 1 30000>;

    scroll {
        layers = <4>;
        input-processors = <&zip_xy_to_scroll_mapper>,
                           <&zip_scroll_scaler 1 14>,
                           <&zip_typing_aware_aml 1 30000>;
    };
};

&mkp_input_listener {
    input-processors = <&zip_typing_aware_aml 1 30000>;
};
```

Adjust the listener name, layer numbers, and scaling values to suit your setup.

### Configuration notes

- **Coordinate transforms and sensitivity scaling.** If you put Typing-Aware AML after the scaler, changing the pointer speed also changes how easily AML activates. Put it before the scaler to adjust pointer speed and the distance you need to roll the ball independently.
- **Scrolling.** If you have a child node for scrolling, convert movement to scrolling before passing it to Typing-Aware AML. With the default settings, this keeps scrolling alone from activating AML. If the input already reaches Typing-Aware AML in the parent node, don't add it again in the child.
- **Mouse buttons.** Make sure both button presses and releases reach the module. No extra configuration is needed if they already reach it through the same input path as the pointer.

If you use the standard `&msc` mouse key behavior to scroll, also add Typing-Aware AML to `&msc_input_listener`. Here's an example with no other processors.

```dts
&msc_input_listener { input-processors = <&zip_typing_aware_aml 1 30000>; };
```

**Enable only one configuration node.** Multiple input paths can use that same node. Reference the same `&zip_typing_aware_aml` with the same layer number and timeout on every path. If the arguments differ, the build will fail.

The module expects one pointer input stream and supports mouse buttons 1–5. I've also tested multiple input paths using the same button number in simulation.

For details, see ZMK's official [Input Processor Usage](https://zmk.dev/docs/keymaps/input-processors/usage) guide.

## Troubleshooting

If the module doesn't work as expected, check these points first.

- Is the mouse layer number correct?
- Is an old AML processor still active?
- Have you configured the correct input listener?
- Have you accidentally overwritten other input processors, such as coordinate transforms or sensitivity scaling?
- In `<&zip_typing_aware_aml 1 30000>`, is the first number your mouse layer number (other than 0) and the second your timeout? Do both numbers match across all references?
- Do mouse button and wheel events reach the module through their respective input paths?
- In keycode mode, does your exit key resolve to `&kp` while the mouse layer is active? This includes `&kp` inherited from another layer through `&trans`. By default, LANG input from taps and macros also counts.
- In position mode, check `excluded-positions` against [ZMK's documentation](https://v0-3-branch.zmk.dev/docs/keymaps/input-processors/temp-layer#user-properties).
- If you use language keys through taps or macros, are both `exit-language` and `exit-language-indirect` enabled?
- If a keypress doesn't extend the timeout, is the action assigned directly to the mouse layer, and is `extend-on-mouse-layer-key` enabled?

If you use a custom sensor or input processing setup, see the [development notes](DEVELOPMENT.md). For general help with ZMK configuration, building, and flashing, see ZMK's [Troubleshooting](https://zmk.dev/docs/troubleshooting) guide.

**Build errors and warnings**

If you see `Typing-Aware AML:` in the build log, look for the message that follows it in the table below.

| Message after `Typing-Aware AML:` | What to check |
| --- | --- |
| ① `enable only one independent detector`<br>② `enable CONFIG_ZMK_POINTING=y`<br>③ `add a reference on an enabled central input listener`<br>④ `check the selected layout and matrix length` | ① More than one configuration node is enabled. Enable just one.<br>② Pointing is disabled. Add `CONFIG_ZMK_POINTING=y` to your `.conf` file.<br>③ No active input path references the module. Add it to `input-processors` on an enabled input listener (on the central half for a split keyboard).<br>④ The layout doesn't match the number of key positions ZMK expects. Check the selected layout and matrix configuration. |
| `different reference arguments; use the same layer and timeout everywhere` | The arguments differ across input paths. Use the same layer number and timeout everywhere. |
| `set layer to 1..1` (example)<br>`set excluded-positions to indices 0..3` (example)<br>`set timeout to 0..2147483647`<br>`set motion-window-ms to 1..2147483647`<br>`set key-press-guard-ms to 0..2147483647`<br>`set motion-threshold-counts to 0..2147483647` | A value is out of range. Use an integer within the range shown in your log. The upper limits for `layer` (first argument) and `excluded-positions` depend on the number of layers and key positions, respectively. `timeout` is the second argument. |
| `use plain keyboard codes 0x70004..0x700a4 or 0x700b0..0x700dd in exit-extra-keycodes` | An entry in `exit-extra-keycodes` is invalid. Use an unmodified keyboard keycode in one of the ranges shown. |
| `no automatic exit; set a positive timeout or enable an effective key exit` | The timeout is 0 and no key can exit AML. Set the second argument to a positive integer or configure an effective key exit. |
| **Warning**<br>`selected key exit is ineffective; configure it or select none for timeout only` | The selected mode has no effective exit keys. Check your exit settings. If you want to use only the timeout, set `exit-mode = "none";`. |

If AML stays active after a drag, release all mouse buttons and press an exit key. If the module still treats a button as held, save your work and restart the keyboard.

### Reverting to your previous setup

Flash the firmware you backed up before installation, or revert your changes to files such as `west.yml`, `.keymap`, and `.overlay` and rebuild.

### Reporting issues

If you find a bug or unexpected behavior in the module itself, I'd appreciate a report through GitHub Issues. Please include your keyboard, ZMK version, relevant configuration, and a description of what happened.

This is a personal project. I can't guarantee support for every setup or keymap, or a response or fix for every report.

## Compatibility and testing

For roBa, moNa2 v2, and torabo-tsuki LP, I tested configurations based on their published firmware using stock [ZMK v0.3.0](https://github.com/zmkfirmware/zmk/tree/edf5c0814fd3ea202e43aad2d68fd32e882a518c) (`edf5c08`) and Typing-Aware AML v0.1.0.

| Environment | What I tested |
| --- | --- |
| [roBa](https://github.com/kumamuk-git/zmk-config-roBa/tree/01ba7ebb90a80aa2c0b394941b662af56f39ca9b) (PMW3610, right half as central) | I disabled the driver's built-in AML, built firmware for both halves with TAAML, and ran host simulations. Not tested on hardware. |
| [moNa2 v2](https://github.com/sayu-hub/zmk-config-moNa2-v2/tree/20abb82a30fc7775f627bbd49c05b1624e137e93) (PMW3610, right half as central, configuration before the move to DYA Studio) | I built firmware for both halves and ran host simulations targeting mouse layer 5. Not tested on hardware or with the DYA Studio configuration. |
| [torabo-tsuki LP](https://github.com/sekigon-gonnoc/zmk-keyboard-torabo-tsuki-lp/tree/c3dfa3c963456b550845b29cf01f549531a0c05e) (PAW3222, right half as central, single trackball) | I built firmware for both halves and ran host simulations. Not tested on hardware, with the original torabo-tsuki, or with the dual-trackball configuration. |
| [ZEN](https://github.com/E24-GH/zen-keyboard) right half (PMW3610, central) with [E24-GH/zmk v0.3-zen](https://github.com/E24-GH/zmk/tree/30849c7b14982f376210afe6b02a539008591fbf) (`30849c7`) | I tested on hardware with custom integration code on the ZEN side. The module itself was unchanged. See below for the checks I ran. |
| Corne and Reviung41 (basic configurations with stock ZMK v0.3.0) | I built six configurations using standard mouse keys and ran simulations on the host and in the stock ZMK simulator. Not tested with a trackball or on hardware. |
| Other keyboards or ZMK versions | Untested. |

The host simulations for roBa, moNa2 v2, and torabo-tsuki LP use representative inputs based on the respective report formats and keymaps. They do not emulate the actual sensors or the entire firmware, and they do not establish hardware compatibility. Depending on your keymap, existing AML implementation, and input processing setup, additional configuration may be needed. When installing TAAML, refer to the keyboard's official configuration and the installation instructions in this README.

On ZEN, I verified that pressing a language key exits AML and that mouse activity keeps it active. I also confirmed that AML stays active throughout a drag and times out after I release the button and leave the keyboard and pointer idle.

This module relies on internal ZMK functions and may not work correctly with other ZMK versions. It assumes that input is processed in a thread. Avoid combining it with other modules that wrap the same internal ZMK functions. Avoid link-time optimization (LTO) and changing key bindings while keys are held.

I can't guarantee compatibility with every keyboard or setup.

## License

Typing-Aware AML is available under the [MIT License](LICENSE).

For ZMK copyright and permission notices, see [ZMK-MIT.txt](ZMK-MIT.txt) (2020) and [ZMK-2024-MIT.txt](ZMK-2024-MIT.txt) (2024). See [PROVENANCE.md](PROVENANCE.md) for the source references and dependencies.

This license applies to the module. If you distribute firmware that includes it, check the licenses of the other components as well.
