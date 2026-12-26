# Typing-Aware AML

[日本語で読む (Japanese)](README.ja.md)

- You move the pointer, start typing, and accidentally trigger a mouse click.
- You think the mouse layer has timed out, only to find that it's still active when you press a key.

Typing-Aware AML is a ZMK module that helps reduce accidental clicks when using an Auto Mouse Layer (AML). It makes it easier to go back to typing after using your pointing device.

When AML activates the mouse layer, pressing a key configured to exit AML (an exit key) deactivates the layer.  
You don't have to wait for the AML timeout or press a layer-switching key. You can type the first character immediately, as long as you start with an exit key.

Since you can exit AML by pressing an exit key while typing, the default timeout is intentionally set to 30 seconds so you can continue using your pointing device comfortably.

By default, pressing a key for a shortcut or macro assigned directly to the mouse layer also extends the timeout.

However, **while AML is active, keys assigned to mouse buttons, shortcuts, or macros on the mouse layer perform those actions instead of typing their usual characters.**

For example, suppose J, K, and L are assigned to the left, middle, and right mouse buttons on your mouse layer. Assuming the clicks don't change the active text field or move the text cursor:

- `apple`: Pressing A exits AML, and the entire word is typed normally.
- `keyboard`: K triggers a middle click. The following E exits AML, and `eyboard` is typed.
- `jump`: J triggers a left click. The following U exits AML, and `ump` is typed.

If you want to start typing with a key assigned to a mouse button, shortcut, or macro, you need to exit AML first.

One way is to press an arrow key before typing, since arrow keys exit AML by default. The arrow key still performs its normal action, so keep in mind that it may move your text cursor.

If your keymap uses language-switching keys, `LANG1` through `LANG5` also exit AML by default without modifiers, including tap actions that send these keycodes. For details and ways to change the exit keys, see [Customize which keys exit AML](#customize-which-keys-exit-aml).

I recommend using the mouse layer for actions related to pointing, such as clicking and switching browser tabs. Consider which keys you also need for typing.

> **How I set up my keymap**
>
> To keep as many letter keys available for typing as possible, I use just J, K, and L for clicks, vertical and horizontal scrolling, and faster pointer movement. My keymap uses combinations of simultaneous presses and holds.
>
> I use the comma/less-than key (`,` / `<`) and the period/greater-than key (`.` / `>`) to switch browser tabs. I also use punctuation keys for the Close shortcut and for opening File Explorer on Windows. These are my own keymap choices, not built-in bindings.

## Getting started

If you already use ZMK's built-in AML, replace your existing AML input processor (the component that processes pointing-device input) with Typing-Aware AML.  
Try the default settings first, then adjust them as needed.

### Before you start

- Back up your current configuration and firmware.
- Make sure your pointing device is working correctly.
- Set up a mouse layer with mouse button bindings, separate from layer 0. The default is layer 1.
- This module expects relative pointer movement (X and Y) from a device such as a trackball.

For split keyboards, configure the input processing on the central side.  
If both halves share the same `.keymap` and the input listener exists on only one side, put the configuration in the central side's `.overlay` file.  
If pointing is not enabled, add `CONFIG_ZMK_POINTING=y` to your `.conf` file.

See [Compatibility and testing](#compatibility-and-testing) for the configurations tested with stock ZMK and a PMW3610-equipped split keyboard.

### 1. Add the module

Add the following to `manifest.projects` in `config/west.yml`.  
Match the indentation of the other entries under `projects:`.

```yaml
- name: zmk-typing-aware-aml
  url: https://github.com/Shin0yamaAo/zmk-typing-aware-aml
  revision: 5ce95e429364085b8141a92f2daac8ca78ed27b7
```

This example uses the exact module revision tested in builds and simulations.

### 2. Set your mouse layer

Add the following to your `.keymap` or `.overlay` file, outside the keymap definition block.

```dts
#include <input/typing-aware-aml.dtsi>

&typing_aware_aml { layer = <1>; };
```

Layer 1 is the default mouse layer. If your keymap uses a different layer, change the number in `layer = <1>;` accordingly.

### 3. Add AML to your input processing

**3-A. If you already use AML**

Replace only the AML part of your existing `input-processors`. For example, change:

**Before**

```dts
<&zip_temp_layer 1 2000>
```

**After**

```dts
<&typing_aware_aml>
```

These snippets show only part of the configuration. Keep the other processors and the commas that separate them. The previous `1 2000` settings do not carry over.  
The defaults are layer 1 and a timeout of **30 seconds**. If you want to keep the previous two-second timeout, change your configuration from step 2 as follows.

```dts
&typing_aware_aml {
    layer = <1>;
    timeout-ms = <2000>;
};
```

Remove any other processors that automatically control the same mouse layer. If your keyboard has its own custom AML implementation, it may require additional integration work.

**3-B. If you're new to AML**

Add `<&typing_aware_aml>` to your pointing device's input processing. If there are no other processors, it will look like this:

```dts
&trackpad_listener { input-processors = <&typing_aware_aml>; };
```

Replace `trackpad_listener` with the name of your keyboard's input listener. If you use coordinate transformations, sensitivity scaling, or other processors, add Typing-Aware AML after them.  
**If you want to keep AML active while clicking or dragging**, check the mouse button input path in either case (3-A or 3-B). For example, if you use `&mkp`, configure `&mkp_input_listener` as well as the regular pointer listener.

For examples with scrolling and mouse buttons, see [Using AML with other input processors](#using-aml-with-other-input-processors).

### 4. Build your firmware

If you build locally, run `west update` first.  
Then build and flash your firmware as usual.

## Testing it out

Open a blank document in a text editor and try the following:

1. Move your pointing device (for example, your trackball) to activate AML.
2. Check that the mouse buttons work on the mouse layer, and place the text cursor where you want to type.
3. Press a key that still types a letter on the mouse layer, such as A.
4. Check that the first character is entered exactly once. Then press a key assigned to a mouse button, such as J, and check that it now types its letter.

If this works as expected, installation is complete.  
If something doesn't work, see [Troubleshooting](#troubleshooting).

## Default settings

Typing-Aware AML uses the following default settings.  
To adjust the main settings first, see [Start with these two settings](#start-with-these-two-settings).

The included preset (`typing-aware-aml.dtsi`) uses these defaults.

| Setting | Default | What it does |
| --- | --- | --- |
| `layer` | 1 | The mouse layer activated by AML. |
| `start-counts` | 48 | AML activation sensitivity. Lower values make it easier to activate; higher values make it harder. |
| `window-ms` | 100 (0.1 seconds) | The time window for measuring movement to determine whether to activate AML. |
| `timeout-ms` | 30000 (30 seconds) | How long AML stays active after the last action that extends the timeout. An exit key deactivates AML immediately. |
| `guard-ms` | 50 (0.05 seconds) | Briefly prevents new AML activation after a keypress. Set to 0 to disable this guard. |
| `extend-on-mouse-layer-key` | Enabled | Extend the timeout on keypresses assigned directly to the mouse layer. |
| `exit-alpha` | Enabled | Exit on letter keys (A–Z, with or without Shift). |
| `exit-number-row` | Enabled | Exit on the number row (0–9, without modifiers). |
| `exit-keypad` | Enabled | Exit on numeric keypad keys (0–9, without modifiers). |
| `exit-arrows` | Enabled | Exit on arrow keys (up, down, left, right, with or without Shift). |
| `exit-language` | Enabled | Exit on language keys (LANG1–LANG5, without modifiers). |
| `exit-language-indirect` | Enabled | Exit on LANG1–LANG5 sent through tap actions, macros, and similar behaviors. |
| `exit-symbols` | Not set | Add individual exit keys such as `/` or `-`. |

For more details, see [Customize which keys exit AML](#customize-which-keys-exit-aml).

### During mouse use

While AML is active, pointer movement, scrolling, and mouse button activity extend the timeout (scrolling or clicking alone cannot activate AML).  

By default, when AML activates the mouse layer automatically, each accepted press of a key assigned directly to that layer restarts the timer from the time of the press. This includes shortcuts and macros. For example, you can keep AML active just by switching browser tabs or using Back and Forward.

Each press counts once. Holding the key or sending multiple keystrokes within a macro does not repeatedly extend the timeout. Actions assigned to other layers, including those inherited through `&trans`, and `&none` (a key that does nothing) do not count toward this extension. Exit keys take priority and deactivate AML.

The inactivity timer is paused while any mouse button is held. A new countdown begins when the last mouse button is released. An exit key can still deactivate the mouse layer during a drag.

To extend the timeout by scrolling or clicking, [configure the corresponding input paths](#using-aml-with-other-input-processors).

## Adjusting the settings

The defaults are a good starting point, but the best settings for you may depend on your pointing device, sensor, and how you use your keyboard.

### Start with these two settings

If you want to adjust how AML feels, try changing `start-counts` and `timeout-ms` first.

| If you find that... | Setting | Example adjustment |
| --- | --- | --- |
| A light touch on the ball activates AML unintentionally | `start-counts` | 48 → 64 |
| You have to move the ball too far to activate AML | `start-counts` | 48 → 32 |
| You want AML to time out sooner | `timeout-ms` | 30000 → 10000 |
| You want AML to stay active longer | `timeout-ms` | 30000 → 60000 |

Change one setting at a time and rebuild so you can tell which adjustment made a difference.  
The actual movement needed to activate AML depends on the sensor and firmware sensitivity settings. Changing `start-counts` does not change pointer speed.

### Example configuration

The snippets below are configuration examples. Edit the `&typing_aware_aml` block you added during setup.  
For example, to make AML a little harder to activate and change the timeout to 10 seconds, use:

```dts
&typing_aware_aml {
    layer = <1>;
    start-counts = <64>;
    timeout-ms = <10000>;
};
```

Settings you leave unspecified keep their default values. It's a good idea to try this without changing `window-ms` or `guard-ms` at first.  
If these two settings aren't enough, or if you want to change which keys exit AML, try the other options below.

### Disable timeout extensions from mouse layer keys

To extend the timeout only through pointer movement, scrolling, or mouse button activity, use the following setting.

```dts
&typing_aware_aml {
    /delete-property/ extend-on-mouse-layer-key;
};
```

This setting leaves the activation and exit conditions unchanged.

### Customize which keys exit AML

By default, letters, number row keys, numeric keypad keys, language keys (LANG1–LANG5), and arrow keys exit AML. You can change these groups to suit how you use your keyboard.

#### Disable exit key groups

For example, if you don't want the arrow keys to exit AML, disable `exit-arrows` with `/delete-property/`.

```dts
&typing_aware_aml {
    layer = <1>;
    /delete-property/ exit-arrows;
};
```

`/delete-property/` lets you disable part of the included preset without editing the module itself.  
You can disable other groups the same way.

| Keys to remove from the exit rules | Add this line |
| --- | --- |
| Letter keys | `/delete-property/ exit-alpha;` |
| Number row keys | `/delete-property/ exit-number-row;` |
| Numeric keypad keys | `/delete-property/ exit-keypad;` |
| Arrow keys | `/delete-property/ exit-arrows;` |
| Language keys | `/delete-property/ exit-language;` |
| Indirect language key input | `/delete-property/ exit-language-indirect;` |

Disabling `exit-language` excludes both directly assigned language keys and LANG input from tap actions, macros, and similar behaviors. Disabling only `exit-language-indirect` keeps directly assigned LANG keys as exit keys.

To enable a group again, remove its `/delete-property/` line.

#### Add symbol keys

Symbols are not exit keys by default, but you can add individual keys with `exit-symbols`.  
If you often start typing with a slash (`/`) or hyphen (`-`), for example when coding or entering commands, you can configure them like this:

```dts
#include <dt-bindings/zmk/keys.h>

&typing_aware_aml {
    layer = <1>;
    exit-symbols = <SLASH MINUS>;
};
```

Separate multiple keycodes with spaces.  
Use the ZMK keycodes assigned in your keymap, rather than the characters that appear on screen.  
See ZMK's official [List of Keycodes](https://zmk.dev/docs/keymaps/list-of-keycodes) for reference.

#### Language keys

Directly assigned language keys, such as `&kp LANG1` and `&kp LANG2`, exit AML by default. The group covers LANG1–LANG5 without modifiers. LANG6–LANG9 and the INT keycodes are not included in the default language group.  
With hold-tap bindings such as `&lt 3 LANG1` and `&mt LCTRL LANG2`, tapping also exits AML if it sends LANG1–LANG5. LANG input from macros, combos, and similar behaviors that use the standard ZMK key behavior (`&kp`) is also included.

If you do not want indirect LANG input to exit AML, disable `exit-language-indirect`. For macros, the exit decision is made when LANG is actually sent.

#### Combine settings

You can combine the options shown above. For example, suppose you want to:

- Make AML a little harder to activate.
- Set the timeout to 10 seconds.
- Prevent arrow keys from exiting AML.
- Add `/` and `-` as exit keys.

Use the following configuration:

```dts
#include <dt-bindings/zmk/keys.h>

&typing_aware_aml {
    layer = <1>;
    start-counts = <64>;
    timeout-ms = <10000>;
    /delete-property/ exit-arrows;
    exit-symbols = <SLASH MINUS>;
};
```

Set `layer` to your own mouse layer number. Settings not specified retain their defaults.  
After making changes, rebuild and flash your firmware.

#### Notes on exit keys

The module checks the keycode and any modifiers when a key binding resolves directly to `&kp`, or when supported indirect LANG input is enabled.  
A transparent binding (`&trans`) works too, as long as it ultimately resolves to `&kp` with a keycode configured to exit AML.

Even a key configured to exit AML will not do so in these cases:

- Combinations with Ctrl, Alt, or GUI (Windows/Command).
- Shift + number keys, Shift + symbol keys, or Shift + language keys.
- Key output from macros or combos (except LANG1–LANG5 when `exit-language-indirect` is enabled).
- Key output from hold-tap behaviors (such as mod-tap or layer-tap), with the same exception.

However, in special configurations such as Lazy Sticky Key, modifiers can be applied after the exit check, so modified LANG input may still exit AML.

For example, Ctrl+A (Select All) won't exit AML. This helps prevent keyboard shortcuts from unintentionally deactivating the mouse layer.  
Use unmodified keyboard keycodes for `exit-symbols`. Keycodes that include a modifier, such as `LS(N1)`, and consumer controls such as volume keys are not supported.  
To keep configuration simple, letters, the number row, the numeric keypad, arrows, and language keys (LANG1–LANG5) can be enabled or disabled as groups. Individual keys within these groups cannot be configured separately. For example, disabling `exit-alpha` and adding `A` to `exit-symbols` won't re-enable A individually.  
Because the module uses HID keycodes to determine whether to exit AML, the decision does not depend on the keyboard layout selected in the OS or the state of Num Lock.  
The module only deactivates mouse layers that it activated automatically. If you hold the mouse layer manually (for example, with `&mo`), typing will not deactivate that layer.

## Using AML with other input processors

If you already use coordinate transformations, sensitivity scaling, or scroll layers, keep those settings and add `&typing_aware_aml` to the existing input processing.  
The example below combines sensitivity scaling, a scroll layer, and mouse keys. Regular pointer movement is scaled by 1.5, while layer 4 converts movement into scrolling and scales it to 1/14.

```dts
#include <input/processors.dtsi>

&trackpad_listener {
    input-processors = <&zip_xy_scaler 3 2>,
                       <&typing_aware_aml>;

    scroll {
        layers = <4>;
        input-processors = <&zip_xy_to_scroll_mapper>,
                           <&zip_scroll_scaler 1 14>,
                           <&typing_aware_aml>;
    };
};

&mkp_input_listener {
    input-processors = <&typing_aware_aml>;
};
```

Adjust the listener name, layer number, and scaling values for your own setup.

### Configuration notes

- **Coordinate transformation and sensitivity scaling:** Add `<&typing_aware_aml>` after the existing processors. If there is already an `input-processors` property, edit its existing list rather than replacing your other processors.
- **Scrolling:** If you have a scroll-specific child node, add AML after its conversion and scaling processors as well. Do not add it twice if the input already reaches the AML processor in the parent node.
- **Mouse buttons:** Make sure both press and release events reach the module. No extra configuration is needed if they're already detected through the same input path as the pointer.

If you also use the standard `&msc` mouse-key behavior for scrolling, add Typing-Aware AML to `&msc_input_listener` as well. If there are no other processors, it will look like this:

```dts
&msc_input_listener { input-processors = <&typing_aware_aml>; };
```

Use **only one active configuration node** and reference the same `&typing_aware_aml` from each input path. A single pointer input stream is assumed. Mouse buttons 1–5 are supported; setups where multiple devices send the same button number are not covered.

For more information about input processing, see ZMK's official [Input Processor Usage](https://zmk.dev/docs/keymaps/input-processors/usage) guide.

## Troubleshooting

If the module doesn't work as expected, check the following:

- Is the mouse layer number correct?
- Is an old AML processor still active?
- Have you configured the correct input listener?
- Have you accidentally overwritten other input processors, such as coordinate transforms or sensitivity scaling?
- Does `layer` specify an existing non-zero layer, and are `start-counts`, `window-ms`, and `timeout-ms` positive integers?
- Do mouse button and wheel events reach the module through their appropriate input paths?
- Does the key used to exit AML resolve directly to `&kp` while the mouse layer is active (except for indirect LANG input)?
- If you use language keys through tap actions or macros, are both `exit-language` and `exit-language-indirect` enabled?
- If a keypress does not extend the timeout, is the action assigned directly to the mouse layer, and is `extend-on-mouse-layer-key` enabled?

If you use a custom sensor or input processing setup, also see [Development notes](DEVELOPMENT.md).  
For general help with ZMK configuration, building, and flashing, see ZMK's official [Troubleshooting](https://zmk.dev/docs/troubleshooting) guide.

### Reverting to your previous setup

Flash the firmware you backed up before installation, or revert your changes to files such as `west.yml`, `.keymap`, and `.overlay` and rebuild.

### Reporting issues

If you find a bug or unexpected behavior in the module itself, I'd appreciate a report through GitHub Issues.  
Please include your keyboard, ZMK version, relevant configuration, and a description of what happened.  
This is a personal project. I cannot guarantee support for every custom setup or keymap, or a response or fix for every report.

## Compatibility and testing

Here is what has been tested so far.

| Environment | Testing |
| --- | --- |
| Stock [ZMK v0.3.0](https://github.com/zmkfirmware/zmk/tree/edf5c0814fd3ea202e43aad2d68fd32e882a518c) (`edf5c08`) | Built for the left half of a Corne (`corne_left`, `nice_nano_v2`) and a standalone Reviung41 (`reviung41`, `nice_nano_v2`). Input handling was simulated on the host. No physical hardware testing on stock ZMK. |
| [ZEN](https://github.com/E24-GH/zen-keyboard) right half (PMW3610, central) with [E24-GH/zmk v0.3-zen](https://github.com/E24-GH/zmk/tree/30849c7b14982f376210afe6b02a539008591fbf) (`30849c7`) | Tested `d57b156`, `8af1c20`, and the revision supporting indirect LANG input (`5ce95e4`) on hardware with ZEN-specific integration code and no changes to the module itself. See below for the checks performed on each revision. |
| Other keyboards or ZMK versions | Not tested. |

On ZEN with the earlier revision (`d57b156`), I verified exit behavior for letters, numbers, and arrow keys, the 30-second timeout, keeping the layer active while dragging, and Bluetooth reconnection. Tab switching, custom vertical and horizontal scroll bindings, 3× pointer speed, and the special exit handling for tap actions on Japanese language-switching keys (kana/eisu) are implemented on the ZEN side.

On ZEN with the revision supporting timeout extension on mouse-layer keypresses (`8af1c20`), I verified two things on hardware. Switching browser tabs extended the timeout, and after about 30 seconds of inactivity following the last tab switch, AML deactivated and normal typing resumed.

The module's handling of directly assigned `LANG1` through `LANG5` as exit keys, introduced in `b1b9c68`, has been checked with builds and simulations only. I have not verified it on hardware.

The revision supporting indirect LANG input (`5ce95e4`) was built in four stock ZMK configurations and for the ZEN right half with the option enabled and disabled. Host simulations were also performed. With the ZEN-specific tap exit handling removed, I verified on hardware that tapping a LANG key exits AML when `exit-language-indirect` is enabled, but does not exit AML when it is disabled.

This module relies on internal ZMK functions and may not work correctly with other ZMK versions.  
It assumes input is processed in a thread context. Avoid combining this module with other modules that wrap the same internal ZMK functions. Do not enable link-time optimization (LTO) or change key bindings while keys are held.

Compatibility with every keyboard and environment is not guaranteed.

## License

Typing-Aware AML is provided under the [MIT License](LICENSE).  
For ZMK copyright notices and permission notices, see [ZMK-MIT.txt](ZMK-MIT.txt) (2020) and [ZMK-2024-MIT.txt](ZMK-2024-MIT.txt) (2024). Referenced source code and dependencies are documented in [PROVENANCE.md](PROVENANCE.md).  
This license applies to this module. When distributing firmware that incorporates it, check the licenses of the other components as well.
