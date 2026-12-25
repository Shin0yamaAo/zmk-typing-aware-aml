# Source record

The new state machine, integration and test harness are offered under MIT
(see LICENSE). The contributor label covers new contributions only. This
private draft does not establish legal title. Earlier implementations were
known to the developer. This is not a formal clean-room process.

* [ZMK v0.3.0](https://github.com/zmkfirmware/zmk/tree/edf5c0814fd3ea202e43aad2d68fd32e882a518c)
  is the reference platform. See ZMK-MIT.txt (2020) and ZMK-2024-MIT.txt
  (2024) for The ZMK Contributors' notices and permission terms.
  app/src/pointing/input_processor_temp_layer.c and app/include/drivers/input_processor.h
  informed the listener interface. This implementation uses one portable
  transition function instead of a layer action queue and per-layer timers.
  app/src/keymap.c, behavior.c, behavior_queue.c, combo.c and the behaviors
  for momentary layers and hold-taps were inspected for dispatch semantics.
  app/include/zmk and app/dts/bindings/input_processors are build dependencies.
  The test doubles model selected interface fields. No extraction of ZMK
  source into tests is needed. No upstream source file is patched.
* [ZMK module template](https://github.com/zmkfirmware/zmk-module-template/tree/4a06cfb728411b01a9b789ba4281f5b4ad24dd4d)
  provided the module layout reference and the 2024 MIT notice. The feature
  name, build rules, processor schema and presets are specific to this project.
* Zephyr headers for devices, input, kernel work and synchronization are
  external dependencies. See the [Zephyr project license](https://github.com/zmkfirmware/zephyr/blob/dacab4875df72109b96cc8977547a0dc04875bcd/LICENSE)
  (Apache-2.0, subject to individual file terms). No Zephyr source files,
  firmware images or SDK binaries are included. Review the complete platform
  and dependency notices independently for firmware distribution.
