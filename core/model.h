// SPDX-License-Identifier: MIT
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/* Usage only. taa_qualifies also checks the keyboard page and modifiers. */
static inline bool taa_language_usage(uint16_t usage) {
    return usage >= 0x90 && usage <= 0x94;
}

enum kind { LETTER, ROW, PAD, DIRECTION, LANGUAGE, KIND_COUNT };
struct options {
    uint32_t distance, span, delay, idle;
    bool accept[KIND_COUNT];
    const uint32_t *extra;
    size_t length;
};

enum phase { SEARCH, REQUEST, LEASE };
struct tracker {
    enum phase phase;
    int64_t allow_at, end, origin;
    int64_t sum[2];
    unsigned held;
    uint8_t stream;
    bool collecting;
};

enum signal { DX, DY, SCROLL, BUTTON_PRESSED, BUTTON_RELEASED, TYPING, MATCH, DISOWN, SERVICE };
struct sample {
    enum signal what;
    int32_t value;
    uint8_t stream;
    bool final;
};
enum action { NOTHING, ENABLE, DISABLE };

enum action taa_advance(struct tracker *, const struct options *, struct sample, int64_t, bool);
bool taa_qualifies(const struct options *, uint32_t, uint8_t);
