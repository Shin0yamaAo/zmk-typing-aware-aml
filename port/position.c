/*
 * Copyright (c) 2024 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 * Search adapted from ZMK v0.3.0 input_processor_temp_layer.c.
 * Use 32-bit positions and a single detector. Scope activation deferral to dispatch.
 */
#include <zmk/events/position_state_changed.h>
#include <zmk/matrix.h>
#include "wiring.h"

#define TAA_POSITION_NODE DT_COMPAT_GET_ANY_STATUS_OKAY(typing_aware_aml)
#if DT_PROP_LEN(TAA_POSITION_NODE, excluded_positions) > 0
static const uint32_t excluded[] = DT_PROP(TAA_POSITION_NODE, excluded_positions);
static bool position_is_excluded(uint32_t position) {
    const uint32_t *end = excluded + ARRAY_SIZE(excluded);
    for (const uint32_t *pos = excluded; pos < end; pos++) {
        if (*pos == position) return true;
    }
    return false;
}

#endif

static bool protect_press(const zmk_event_t *event) {
#if DT_PROP_LEN(TAA_POSITION_NODE, excluded_positions) > 0
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(event);
    if (ev && ev->state && ev->position < ZMK_KEYMAP_LEN && !position_is_excluded(ev->position)) {
        taa_begin_position_dispatch();
        return true;
    }
#endif
    return false;
}

/* Keep ZMK's original routing, listener cursor, event object and return value.
 * No synthetic re-dispatch; every synchronous call balances its own scope. */
#define TAA_WRAP_DISPATCH(name, signature, args)                                    \
    extern __typeof__(zmk_event_manager_##name) __real_zmk_event_manager_##name; \
    int __wrap_zmk_event_manager_##name signature {                              \
        bool protect = protect_press(event);                                     \
        int result = __real_zmk_event_manager_##name args;                       \
        if (protect) taa_end_position_dispatch();                                         \
        return result;                                                          \
    }

TAA_WRAP_DISPATCH(raise, (zmk_event_t *event), (event))
TAA_WRAP_DISPATCH(release, (zmk_event_t *event), (event))
TAA_WRAP_DISPATCH(raise_at, (zmk_event_t *event, const struct zmk_listener *listener), (event, listener))
TAA_WRAP_DISPATCH(raise_after, (zmk_event_t *event, const struct zmk_listener *listener), (event, listener))
