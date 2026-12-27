// SPDX-License-Identifier: MIT
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/* Usage only. taa_is_exit_keycode also checks the keyboard page and modifiers. */
static inline bool taa_language_usage(uint16_t usage) {
    return usage >= 0x90 && usage <= 0x94;
}

enum taa_kind { TAA_KIND_LETTER, TAA_KIND_ROW, TAA_KIND_PAD, TAA_KIND_DIRECTION, TAA_KIND_LANGUAGE, TAA_KIND_COUNT };
struct taa_options {
    uint32_t distance, span, delay, idle;
    bool drag_hold, all_events;
    bool accept[TAA_KIND_COUNT];
    const uint32_t *extra;
    size_t length;
};

enum taa_phase { TAA_PHASE_MONITORING, TAA_PHASE_ACTIVATION_PENDING, TAA_PHASE_AUTO_OWNED };
/* The stock listener index is a DT instance number. Standalone tests can
 * supply any uint8_t index. Both builds use fixed storage and no allocator. */
#ifdef __ZEPHYR__
#include <zephyr/devicetree.h>
#define TAA_LISTENER_COUNT DT_NUM_INST_STATUS_OKAY(zmk_input_listener)
#else
#define TAA_LISTENER_COUNT (UINT8_MAX + 1u)
#endif

struct taa_button_state {
    uint16_t count[5];
    uint8_t pressed, released;
};

struct taa_tracker {
    enum taa_phase phase;
    int64_t allow_at, end, origin;
    int64_t sum[2];
    unsigned held;
    uint8_t stream;
    bool collecting, moving;
    int32_t pending[2];
    struct taa_button_state buttons[TAA_LISTENER_COUNT];
};

enum taa_signal { TAA_SIGNAL_DX, TAA_SIGNAL_DY, TAA_SIGNAL_SCROLL, TAA_SIGNAL_BUTTON_PRESSED, TAA_SIGNAL_BUTTON_RELEASED, TAA_SIGNAL_OTHER, TAA_SIGNAL_KEYCODE_PRESS, TAA_SIGNAL_EXIT_MATCH, TAA_SIGNAL_DISOWN, TAA_SIGNAL_SERVICE };
struct taa_sample {
    enum taa_signal what;
    int32_t value;
    uint8_t stream;
    bool final;
};
enum taa_action { TAA_ACTION_NONE, TAA_ACTION_ACTIVATE_LAYER, TAA_ACTION_DEACTIVATE_LAYER };

enum taa_action taa_advance(struct taa_tracker *, const struct taa_options *, struct taa_sample, int64_t, bool);
bool taa_is_exit_keycode(const struct taa_options *, uint32_t, uint8_t);
