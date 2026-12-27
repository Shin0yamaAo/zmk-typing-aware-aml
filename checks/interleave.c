// SPDX-License-Identifier: MIT
/* Native test only. Force a pointer report and worker inside position dispatch. */
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>
#include "../core/model.h"

extern void taa_handle_sample(struct taa_sample input);
static int inject(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *p = as_zmk_position_state_changed(eh);
    if (p && p->state && (p->position == 1 || p->position == 5 || p->position == 7)) {
        taa_handle_sample((struct taa_sample){.what=TAA_SIGNAL_DX, .value=48, .final=true});
        taa_handle_sample((struct taa_sample){.what=TAA_SIGNAL_SERVICE});
        printk("INTERLEAVE %u layer=%d\n", p->position, zmk_keymap_layer_active(1));
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(interleave,inject);
ZMK_SUBSCRIPTION(interleave,zmk_position_state_changed);
