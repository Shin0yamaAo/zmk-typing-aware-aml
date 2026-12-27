// SPDX-License-Identifier: MIT
/* Native-only source: submit one XY + wheel packet through Zephyr input. */
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>

static int report_probe(const zmk_event_t *event) {
    const struct zmk_position_state_changed *p = as_zmk_position_state_changed(event);
    if (p) {
        printk("REPORT %u down=%d layer=%d\n", p->position, p->state, zmk_keymap_layer_active(1));
        if (p->state && p->position == 0) {
            const struct device *dev = DEVICE_DT_GET(DT_NODELABEL(mmv));
            input_report_rel(dev, INPUT_REL_X, 48, false, K_FOREVER);
            input_report_rel(dev, INPUT_REL_WHEEL, 1, true, K_FOREVER);
        }
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(report_test, report_probe);
ZMK_SUBSCRIPTION(report_test, zmk_position_state_changed);
