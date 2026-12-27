# Sources and licenses for Typing-Aware AML

[日本語で読む (Japanese)](PROVENANCE.ja.md) · [English README](README.md) · [Development guide](DEVELOPMENT.md)

Typing-Aware AML is an external module developed for [ZMK v0.3.0 (edf5c08)][zmk]. The code developed for this module uses pointer movement to decide when to activate the mouse layer. It also preserves the first letter you type when you exit AML and prevents AML from turning off a layer you activated manually.

## Code and test files adapted from ZMK

| File | Source and changes |
| --- | --- |
| [port/position.c](port/position.c) | I adapted [`position_is_excluded()`][search] from ZMK's built-in Temporary Layer Input Processor. The list of key positions that don't trigger an exit now uses 32-bit values. |
| [Test keymap](checks/native/native_posix_64.keymap) | I adapted [ZMK's test for exiting the mouse layer by key position][keymap]. I changed the key bindings and input sequence to test two cases. One key exits the layer and types a letter. Another sends a mouse click. |
| [Simulator configuration](checks/native/native_posix_64.conf) | I added a license identifier to [the configuration file for the same test][conf]. The settings are unchanged. |

## References and development background

- **ZMK** — I looked at how ZMK [resolves key bindings][keys], [applies button presses before releases at the end of an input report][buttons], and [tracks multiple presses of the same button][hid]. I used the [official template][template] as a guide to the module structure. The input processor uses ZMK's [standard definition][params] for its two arguments.
- **QMK** — I drew on the way QMK keeps the mouse layer active while you use the mouse and turns it off when you start typing. I checked this behavior against the [official QMK 0.29.0 documentation][qmk].
- **Design inspiration** — [This Japanese-language article about the Keyball39 by 魚住惇](https://kodawari.substack.com/p/keyball39) helped me think about when to switch from mouse use back to typing.
- **[ZEN](https://github.com/E24-GH/zen-keyboard)** — Prototyping on ZEN helped me explore how to make the transition from mouse use to typing feel natural. The integration code used for hardware testing is maintained separately with the ZEN firmware.

## License scope

The [MIT License](LICENSE) applies to the new work in this module. If you redistribute the complete module, keep `LICENSE` together with the following copyright and permission notices.

- [ZMK-MIT.txt](ZMK-MIT.txt) — Copyright (c) 2020 The ZMK Contributors ([original text in ZMK][license])
- [ZMK-2024-MIT.txt](ZMK-2024-MIT.txt) — Copyright (c) 2024 The ZMK Contributors ([original text in the official template][license24]). The same copyright notice appears in the source code for ZMK's Temporary Layer Input Processor.

If you distribute firmware that includes this module, also check the licenses of ZMK, [Zephyr][zephyr], keyboard-specific code, and any other software included in the firmware.

[zmk]: https://github.com/zmkfirmware/zmk/tree/edf5c0814fd3ea202e43aad2d68fd32e882a518c
[search]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/pointing/input_processor_temp_layer.c#L45-L59
[keymap]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/tests/pointing/mouse-move/processors/temp_layer/2a-deactivate-layer-position-trigger/native_posix_64.keymap
[conf]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/tests/pointing/mouse-move/processors/temp_layer/2a-deactivate-layer-position-trigger/native_posix_64.conf
[keys]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/keymap.c#L688-L739
[buttons]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/pointing/input_listener.c#L294-L320
[hid]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/hid.c#L376-L415
[template]: https://github.com/zmkfirmware/zmk-module-template/blob/4a06cfb728411b01a9b789ba4281f5b4ad24dd4d/zephyr/module.yml
[params]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/dts/bindings/input_processors/ip_two_param.yaml
[qmk]: https://github.com/qmk/qmk_firmware/blob/75a037d2f0f9c54bad8e2f68ae82134559c92f22/docs/features/pointing_device.md?plain=1#L719-L723
[license]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/LICENSE
[license24]: https://github.com/zmkfirmware/zmk-module-template/blob/4a06cfb728411b01a9b789ba4281f5b4ad24dd4d/LICENSE
[zephyr]: https://github.com/zmkfirmware/zephyr/blob/dacab4875df72109b96cc8977547a0dc04875bcd/LICENSE
