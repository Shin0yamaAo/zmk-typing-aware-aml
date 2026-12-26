// SPDX-License-Identifier: MIT
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/hid.h>
#include <zmk/keymap.h>
#include <zmk/matrix.h>
#include <zmk/behavior.h>
#include "wiring.h"
#include "taa_activity.h"

#define TARGET OPT(layer)
BUILD_ASSERT(TARGET > 0 && TARGET < ZMK_KEYMAP_LAYERS_LEN, "AML layer must exist above zero");
#define POSITIVE(p) BUILD_ASSERT(OPT(p) && OPT(p) <= INT32_MAX, "Invalid AML " #p)
POSITIVE(start_counts);
POSITIVE(timeout_ms);
POSITIVE(window_ms);
BUILD_ASSERT(OPT(guard_ms) <= INT32_MAX, "Invalid AML guard_ms");

#if DT_NODE_HAS_PROP(SENSOR_NODE, exit_symbols)
#define VERIFY_KEY(n,p,i) BUILD_ASSERT(DT_PROP_BY_IDX(n,p,i) >= 0x70004 && \
                                       DT_PROP_BY_IDX(n,p,i) <= 0x700df, "Expected plain keyboard usage");
DT_FOREACH_PROP_ELEM(SENSOR_NODE, exit_symbols, VERIFY_KEY)
static const uint32_t additional[] = OPT(exit_symbols);
#endif

static const struct options profile = {
    .span = OPT(window_ms), .distance = OPT(start_counts),
    .idle = OPT(timeout_ms), .delay = OPT(guard_ms),
    .accept = {[LETTER] = OPT(exit_alpha), [DIRECTION] = OPT(exit_arrows),
               [ROW] = OPT(exit_number_row), [PAD] = OPT(exit_keypad),
               [LANGUAGE] = OPT(exit_language)},
#if DT_NODE_HAS_PROP(SENSOR_NODE, exit_symbols)
    .length = ARRAY_SIZE(additional), .extra = additional,
#endif
};

static struct tracker session;
static uint64_t lease_id;
static K_MUTEX_DEFINE(taa_serial);
static void wake(struct k_work *unused) { taa_consume((struct sample){.what = SERVICE}); }
static K_WORK_DELAYABLE_DEFINE(taa_alarm_work, wake);

extern __typeof__(zmk_keymap_layer_activate) __real_zmk_keymap_layer_activate;
extern __typeof__(zmk_behavior_invoke_binding) __real_zmk_behavior_invoke_binding;

static void schedule_expiry(void) {
    if (!session.held) {
        k_work_reschedule(&taa_alarm_work, K_MSEC(MAX(session.end - k_uptime_get(), 0)));
    }
}

/* Do not hold taa_serial across a behavior. Its callbacks may end this
 * lease, start a different one or advance the deadline independently. */
struct taa_press taa_begin_press(unsigned layer) {
    struct taa_press press = {0};
    if (!OPT(extend_on_mouse_layer_key) || layer != TARGET) return press;
    k_mutex_lock(&taa_serial, K_FOREVER);
    if (session.phase == LEASE && zmk_keymap_layer_active(TARGET)) {
        press.lease = lease_id;
        press.at = k_uptime_get();
    }
    k_mutex_unlock(&taa_serial);
    return press;
}

void taa_accept_press(struct taa_press press) {
    if (!OPT(extend_on_mouse_layer_key) || !press.lease) return;
    k_mutex_lock(&taa_serial, K_FOREVER);
    if (session.phase == LEASE && lease_id == press.lease && zmk_keymap_layer_active(TARGET)) {
        int64_t deadline = press.at + profile.idle;
        if (deadline > session.end) {
            session.end = deadline;
            schedule_expiry();
        }
    }
    k_mutex_unlock(&taa_serial);
}

void taa_consume(struct sample input) {
    k_mutex_lock(&taa_serial, K_FOREVER);
    bool visible = zmk_keymap_layer_active(TARGET);
    enum action command = taa_advance(&session, &profile, input, k_uptime_get(), visible);
    /* A callback can send another event while the layer changes. Schedule
       from the state left by that callback, never from an earlier snapshot. */
    if (command == ENABLE) {
        ++lease_id;
        __real_zmk_keymap_layer_activate(TARGET);
    } else if (command == DISABLE) {
        zmk_keymap_layer_deactivate(TARGET);
    }
    if (session.phase == REQUEST) {
        k_work_reschedule(&taa_alarm_work, K_NO_WAIT);
    } else if (session.phase == LEASE) {
        schedule_expiry();
    }
    k_mutex_unlock(&taa_serial);
}

/* In stock ZMK a repeated layer-on call can be silent. */
int __wrap_zmk_keymap_layer_activate(zmk_keymap_layer_id_t id) {
    if (id != TARGET) return __real_zmk_keymap_layer_activate(id);
    k_mutex_lock(&taa_serial, K_FOREVER);
    taa_consume((struct sample){.what = DISOWN});
    int result = __real_zmk_keymap_layer_activate(id);
    k_mutex_unlock(&taa_serial);
    return result;
}

static int guard_event(const zmk_event_t *event) {
    const struct zmk_layer_state_changed *edge = as_zmk_layer_state_changed(event);
    const struct zmk_keycode_state_changed *press = as_zmk_keycode_state_changed(event);
    if (edge && edge->layer == TARGET && !edge->state) taa_consume((struct sample){.what = DISOWN});
    if (press && press->state) taa_consume((struct sample){.what = TYPING});
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(typing_watch, guard_event);
ZMK_SUBSCRIPTION(typing_watch, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(typing_watch, zmk_keycode_state_changed);

int __wrap_zmk_behavior_invoke_binding(const struct zmk_behavior_binding *slot,
                                       struct zmk_behavior_binding_event source, bool down) {
    struct taa_press press = {0};
    if (down && slot && slot->behavior_dev) {
        /* Synthetic calls can carry virtual positions or no keymap layer. */
        bool direct = (unsigned)source.layer < ZMK_KEYMAP_LAYERS_LEN &&
                      source.position < ZMK_KEYMAP_LEN && source.position <= UINT8_MAX &&
                      slot == zmk_keymap_get_layer_binding_at_idx(source.layer, source.position);
        if (!direct && !(OPT(exit_language_indirect) && profile.accept[LANGUAGE] &&
                         taa_language_usage((uint16_t)slot->param1))) {
            return __real_zmk_behavior_invoke_binding(slot, source, down);
        }
        const struct device *dev = zmk_behavior_get_binding(slot->behavior_dev);
        if (dev == DEVICE_DT_GET(DT_NODELABEL(kp))) {
            uint8_t mods = zmk_hid_get_keyboard_report()->body.modifiers;
            mods |= zmk_hid_get_explicit_mods();
            struct zmk_behavior_binding first = *slot;
            if (taa_qualifies(&profile, first.param1, mods)) {
                taa_consume((struct sample){.what = MATCH});
                return __real_zmk_behavior_invoke_binding(&first, source, true);
            }
        }
        /* Standard &none consumes the press with success but performs no action. */
        if (direct && dev && dev != DEVICE_DT_GET_OR_NULL(DT_NODELABEL(none))) {
            press = taa_begin_press(source.layer);
        }
    }
    int result = __real_zmk_behavior_invoke_binding(slot, source, down);
    if (result == 0 && press.lease) taa_accept_press(press);
    return result;
}
