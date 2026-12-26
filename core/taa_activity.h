// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

/* Internal adapter interface. Only bracket a verified top-level physical press.
 * Finish once, on success (opaque result), never for generated keystrokes. */
struct taa_press {
    uint64_t lease;
    int64_t at;
};
struct taa_press taa_begin_press(unsigned layer);
void taa_accept_press(struct taa_press press);
