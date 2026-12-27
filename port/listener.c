// SPDX-License-Identifier: MIT
#include <drivers/input_processor.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include "wiring.h"

static int taa_handle_input_event(const struct device *self, struct input_event *e, uint32_t param1, uint32_t param2,
                   struct zmk_input_processor_state *context) {
#if TAA_HOST_SIDE
    if (param1 != TAA_TARGET_LAYER || param2 != TAA_TIMEOUT_MS) return ZMK_INPUT_PROC_CONTINUE;
    struct taa_sample input = {.what = TAA_SIGNAL_OTHER, .final = e->sync, .value = e->value};
    if (context) input.stream = context->input_device_index;
    switch (e->type) {
    case INPUT_EV_REL:
        switch (e->code) {
        case INPUT_REL_X: input.what = TAA_SIGNAL_DX; break;
        case INPUT_REL_Y: input.what = TAA_SIGNAL_DY; break;
        case INPUT_REL_HWHEEL:
        case INPUT_REL_WHEEL: input.what = TAA_SIGNAL_SCROLL; break;
        default: break;
        }
        break;
    case INPUT_EV_KEY:
        if (e->code < INPUT_BTN_0 || e->code > INPUT_BTN_4) break;
        input.what = e->value ? TAA_SIGNAL_BUTTON_PRESSED : TAA_SIGNAL_BUTTON_RELEASED;
        input.value = BIT(e->code - INPUT_BTN_0);
        break;
    default: break;
    }
    /* Even an unrecognized event may close an XY or button report. */
    taa_handle_sample(input);
#endif
    return ZMK_INPUT_PROC_CONTINUE;
}

static const struct zmk_input_processor_driver_api observer = { .handle_event = taa_handle_input_event };
DEVICE_DT_DEFINE(TAA_SENSOR_NODE, NULL, NULL, NULL, NULL, POST_KERNEL,
                 CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &observer);
