// SPDX-License-Identifier: MIT
#include <drivers/input_processor.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include "wiring.h"

static int observe(const struct device *self, struct input_event *e, uint32_t a, uint32_t b,
                   struct zmk_input_processor_state *context) {
#if HOST_SIDE
    struct sample input = {.final = e->sync, .value = e->value};
    if (context) input.stream = context->input_device_index;
    switch (e->type) {
    case INPUT_EV_REL:
        switch (e->code) {
        case INPUT_REL_X: input.what = DX; break;
        case INPUT_REL_Y: input.what = DY; break;
        case INPUT_REL_HWHEEL:
        case INPUT_REL_WHEEL: input.what = SCROLL; break;
        default: return ZMK_INPUT_PROC_CONTINUE;
        }
        break;
    case INPUT_EV_KEY:
        if (e->code < INPUT_BTN_0 || e->code > INPUT_BTN_4) return ZMK_INPUT_PROC_CONTINUE;
        input.what = e->value ? BUTTON_PRESSED : BUTTON_RELEASED;
        input.value = BIT(e->code - INPUT_BTN_0);
        break;
    default: return ZMK_INPUT_PROC_CONTINUE;
    }
    taa_consume(input);
#endif
    return ZMK_INPUT_PROC_CONTINUE;
}

static const struct zmk_input_processor_driver_api observer = { .handle_event = observe };
DEVICE_DT_DEFINE(SENSOR_NODE, NULL, NULL, NULL, NULL, POST_KERNEL,
                 CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &observer);
