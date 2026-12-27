// SPDX-License-Identifier: MIT
#include "model.h"

/* Keyboard page, USB HID usage IDs. Group membership is independent of layout. */
bool taa_is_exit_keycode(const struct taa_options *o, uint32_t key, uint8_t physical) {
    unsigned shifts = 0x22;
    unsigned mods = physical | (key >> 24);
    unsigned page = (key >> 16) & 255;
    uint16_t u = (uint16_t)key;
    if ((page && page != 7) || (mods & ~shifts)) return false;

    if (u >= 4 && u <= 29) return o->accept[TAA_KIND_LETTER];
    if (u >= 79 && u <= 82) return o->accept[TAA_KIND_DIRECTION];
    if (mods != 0) return false;
    if (u >= 30 && u <= 39) return o->accept[TAA_KIND_ROW];
    if (u >= 89 && u <= 98) return o->accept[TAA_KIND_PAD];
    if (taa_language_usage(u)) return o->accept[TAA_KIND_LANGUAGE]; /* LANG1 through LANG5 */
    for (size_t i = 0; i < o->length; ++i) {
        if ((uint16_t)o->extra[i] == u) return true;
    }
    return false;
}

/* Limit arithmetic even for a broken stream that never ends a frame. */
static int64_t integrate(int64_t total, int32_t step) {
    int64_t next = total + step;
    if (next > INT32_MAX) return INT32_MAX;
    if (next < -INT32_MAX) return -INT32_MAX;
    return next;
}

static bool motion_threshold_reached(struct taa_tracker *t, struct taa_sample s, int64_t now, const struct taa_options *o) {
    bool xy = s.what == TAA_SIGNAL_DX || s.what == TAA_SIGNAL_DY;
    if (s.stream != t->stream) {
        /* Another listener cannot finish an open report. Only a change of
         * motion source discards the completed distance accumulated so far. */
        t->moving = false;
        if (!xy) return false;
        t->collecting = false;
        t->stream = s.stream;
    }
    if (o->distance && now - t->origin >= o->span) {
        t->collecting = t->moving = false;
    }
    if (xy && s.value) {
        if (!t->moving) {
            if (!t->collecting) t->origin = now;
            t->pending[0] = t->collecting ? (int32_t)t->sum[0] : 0;
            t->pending[1] = t->collecting ? (int32_t)t->sum[1] : 0;
            t->moving = true;
        }
        if (o->distance) {
            unsigned axis = s.what == TAA_SIGNAL_DY;
            t->pending[axis] = (int32_t)integrate(t->pending[axis], s.value);
        }
    }
    if (!s.final || !t->moving) return false;
    t->moving = false;
    if (!o->distance) return true;
    t->collecting = true;
    t->sum[0] = t->pending[0];
    t->sum[1] = t->pending[1];
    int64_t radius = o->distance;
    return t->sum[0]*t->sum[0] + t->sum[1]*t->sum[1] >= radius*radius;
}

/* ZMK v0.3.0 input_listener.c collects one set/clear per button per
 * synchronized report. Distinct reports on one listener can be separate
 * physical keys. Only a release from the matching listener spends a press. */
static bool track_buttons(struct taa_tracker *t, struct taa_sample s) {
    unsigned stream = s.stream;
    if (stream >= TAA_LISTENER_COUNT) return false;
    struct taa_button_state *b = &t->buttons[stream];
    if (s.what == TAA_SIGNAL_BUTTON_PRESSED) b->pressed |= (uint8_t)s.value;
    if (s.what == TAA_SIGNAL_BUTTON_RELEASED) b->released |= (uint8_t)s.value;
    if (!s.final || !(b->pressed | b->released)) return false;

    /* Until sync, keep the previous HID state. Buttons are independent:
     * apply set before clear for each one, widening before saturation. */
    bool activity = false;
    for (unsigned i = 0; i < 5; ++i) {
        unsigned mask = 1u << i;
        if (!((b->pressed | b->released) & mask)) continue;
        uint32_t count = b->count[i];
        if (b->pressed & mask) ++count;
        if (!count) continue; /* Unmatched release on this listener. */
        activity = true;
        if (b->released & mask) --count;
        b->count[i] = count > UINT16_MAX ? UINT16_MAX : (uint16_t)count;
        if (count) {
            t->held |= mask;
        } else {
            t->held &= ~mask;
            for (unsigned j = 0; j < TAA_LISTENER_COUNT; ++j) {
                if (t->buttons[j].count[i]) {
                    t->held |= mask;
                    break;
                }
            }
        }
    }
    b->pressed = b->released = 0;
    return activity;
}

static void clear_auto_activation_state(struct taa_tracker *t) {
    t->phase = TAA_PHASE_MONITORING;
    t->collecting = t->moving = false;
    t->end = 0;
}

enum taa_action taa_advance(struct taa_tracker *t, const struct taa_options *o, struct taa_sample s,
                    int64_t now, bool on) {
    if ((on && t->phase != TAA_PHASE_AUTO_OWNED) || (!on && t->phase == TAA_PHASE_AUTO_OWNED)) clear_auto_activation_state(t);
    switch (s.what) {
    case TAA_SIGNAL_KEYCODE_PRESS:
    case TAA_SIGNAL_EXIT_MATCH:
        t->allow_at = now + o->delay;
        if (s.what == TAA_SIGNAL_EXIT_MATCH || (o->delay && t->phase != TAA_PHASE_AUTO_OWNED)) {
            bool release = t->phase == TAA_PHASE_AUTO_OWNED;
            clear_auto_activation_state(t);
            return release ? TAA_ACTION_DEACTIVATE_LAYER : TAA_ACTION_NONE;
        }
        return TAA_ACTION_NONE;
    case TAA_SIGNAL_DISOWN:
        clear_auto_activation_state(t);
        return TAA_ACTION_NONE;
    case TAA_SIGNAL_SERVICE:
        if (t->phase == TAA_PHASE_MONITORING) return TAA_ACTION_NONE;
        if (o->idle && !t->held && now >= t->end) {
            clear_auto_activation_state(t);
            return on ? TAA_ACTION_DEACTIVATE_LAYER : TAA_ACTION_NONE;
        }
        if (t->phase == TAA_PHASE_ACTIVATION_PENDING) {
            t->phase = TAA_PHASE_AUTO_OWNED;
            return TAA_ACTION_ACTIVATE_LAYER;
        }
        return TAA_ACTION_NONE;
    case TAA_SIGNAL_BUTTON_PRESSED:
    case TAA_SIGNAL_BUTTON_RELEASED:
    case TAA_SIGNAL_OTHER:
    case TAA_SIGNAL_SCROLL:
    case TAA_SIGNAL_DX:
    case TAA_SIGNAL_DY:
        break;
    }
    bool button_sync = o->drag_hold && track_buttons(t, s);
    bool xy = s.what == TAA_SIGNAL_DX || s.what == TAA_SIGNAL_DY;
    if (t->phase == TAA_PHASE_MONITORING) {
        if (on || now < t->allow_at) return TAA_ACTION_NONE;
        if (!motion_threshold_reached(t, s, now, o) && (xy || !o->all_events)) {
            return TAA_ACTION_NONE;
        }
        t->phase = TAA_PHASE_ACTIVATION_PENDING;
    } else if (!button_sync) {
        /* A final release can be committed by an otherwise idle sync. */
        if (xy && !s.value) return TAA_ACTION_NONE;
        if (!o->all_events && (s.what == TAA_SIGNAL_OTHER ||
            (s.what == TAA_SIGNAL_SCROLL && !s.value))) return TAA_ACTION_NONE;
    }
    if (o->idle && t->phase != TAA_PHASE_MONITORING) t->end = now + o->idle;
    return TAA_ACTION_NONE;
}
