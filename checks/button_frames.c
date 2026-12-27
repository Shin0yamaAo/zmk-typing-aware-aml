// SPDX-License-Identifier: MIT
/* Native-only probe. Each step uses the actual input listener and HID. */
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>

static int inject_frame(const zmk_event_t *event) {
    const struct zmk_position_state_changed *p = as_zmk_position_state_changed(event);
    if (!p || p->position != 0) return ZMK_EV_EVENT_BUBBLE;
    const struct device *dev = DEVICE_DT_GET(DT_NODELABEL(mmv));
    static unsigned index;
    printk("FRAME %u layer=%d\n", index, zmk_keymap_layer_active(1));
    switch (index++) {
    case 0: case 2: case 8: case 14:
        input_report_rel(dev, INPUT_REL_X, 48, true, K_FOREVER);
        break;
    case 15: case 4:
        input_report_key(dev, INPUT_BTN_0, 0, false, K_FOREVER);
        input_report_key(dev, INPUT_BTN_0, 1, true, K_FOREVER);
        break;
    case 1: case 10:
        input_report_key(dev, INPUT_BTN_0, 1, false, K_FOREVER);
        input_report_key(dev, INPUT_BTN_0, 0, true, K_FOREVER);
        break;
    case 3: case 9:
        input_report_key(dev, INPUT_BTN_0, 1, false, K_FOREVER);
        input_report_key(dev, INPUT_BTN_0, 1, true, K_FOREVER);
        break;
    case 5: case 11:
        input_report_key(dev, INPUT_BTN_0, 0, false, K_FOREVER);
        input_report_key(dev, INPUT_BTN_0, 0, false, K_FOREVER);
        break;
    case 6: case 12:
        input_report_rel(dev, index == 7 ? INPUT_REL_WHEEL : INPUT_REL_Y, 0, true, K_FOREVER);
        break;
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(frame_probe, inject_frame);
ZMK_SUBSCRIPTION(frame_probe, zmk_position_state_changed);
