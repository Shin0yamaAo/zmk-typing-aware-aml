// SPDX-License-Identifier: MIT
#include "model.h"

/* Keyboard page, USB HID usage IDs. Group membership is independent of layout. */
bool taa_qualifies(const struct options *o, uint32_t key, uint8_t physical) {
    unsigned shifts = 0x22;
    unsigned mods = physical | (key >> 24);
    unsigned page = (key >> 16) & 255;
    uint16_t u = (uint16_t)key;
    if ((page && page != 7) || (mods & ~shifts)) return false;

    if (u >= 4 && u <= 29) return o->accept[LETTER];
    if (u >= 79 && u <= 82) return o->accept[DIRECTION];
    if (mods != 0) return false;
    if (u >= 30 && u <= 39) return o->accept[ROW];
    if (u >= 89 && u <= 98) return o->accept[PAD];
    if (u >= 0x90 && u <= 0x94) return o->accept[LANGUAGE]; /* LANG1 through LANG5 */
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

static bool crossed(struct tracker *t, struct sample s, int64_t now, const struct options *o) {
    if (!t->collecting || t->stream != s.stream || now - t->origin >= o->span) {
        t->sum[0] = t->sum[1] = 0;
        t->collecting = s.value != 0;
        t->origin = now;
        t->stream = s.stream;
    }
    unsigned axis = s.what == DY;
    t->sum[axis] = integrate(t->sum[axis], s.value);
    int64_t radius = o->distance;
    return s.final && t->sum[0]*t->sum[0] + t->sum[1]*t->sum[1] >= radius*radius;
}

static void forget(struct tracker *t) {
    t->phase = SEARCH;
    t->collecting = false;
    t->end = 0;
}

enum action taa_advance(struct tracker *t, const struct options *o, struct sample s,
                    int64_t now, bool on) {
    if ((on && t->phase != LEASE) || (!on && t->phase == LEASE)) forget(t);
    switch (s.what) {
    case TYPING:
    case MATCH:
        t->allow_at = now + o->delay;
        if (s.what == MATCH || (o->delay && t->phase != LEASE)) {
            bool release = t->phase == LEASE;
            forget(t);
            return release ? DISABLE : NOTHING;
        }
        return NOTHING;
    case DISOWN:
        forget(t);
        return NOTHING;
    case SERVICE:
        if (t->phase == SEARCH) return NOTHING;
        if (!t->held && now >= t->end) {
            forget(t);
            return on ? DISABLE : NOTHING;
        }
        if (t->phase == REQUEST) {
            t->phase = LEASE;
            return ENABLE;
        }
        return NOTHING;
    case BUTTON_PRESSED:
        t->held |= (unsigned)s.value;
        break;
    case BUTTON_RELEASED:
        t->held &= ~(unsigned)s.value;
        break;
    case SCROLL:
        if (!s.value) return NOTHING;
        break;
    case DX:
    case DY:
        if (t->phase == SEARCH) {
            if (on || now < t->allow_at || !crossed(t, s, now, o)) return NOTHING;
            t->phase = REQUEST;
        } else if (!s.value) return NOTHING;
        break;
    }
    if (t->phase != SEARCH) t->end = now + o->idle;
    return NOTHING;
}
