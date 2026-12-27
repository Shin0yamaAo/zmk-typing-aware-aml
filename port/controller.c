// SPDX-License-Identifier: MIT
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/hid.h>
#include <zmk/keymap.h>
#include <zmk/matrix.h>
#include <zmk/behavior.h>
#include "wiring.h"
#include "taa_activity.h"

#define TAA_TARGET TAA_TARGET_LAYER
BUILD_ASSERT(TAA_POSITION_COUNT == ZMK_KEYMAP_LEN,
             "Typing-Aware AML: check the selected layout and matrix length");

#if DT_PROP_LEN_OR(TAA_SENSOR_NODE, exit_extra_keycodes, 0)
static const uint32_t additional[] = TAA_OPT(exit_extra_keycodes);
#endif

static const struct taa_options profile = {
    .span = TAA_OPT(motion_window_ms), .distance = TAA_OPT(motion_threshold_counts),
    .drag_hold = TAA_OPT(drag_hold), .all_events = DT_ENUM_IDX(TAA_SENSOR_NODE, activation_scope),
    .idle = TAA_TIMEOUT_MS, .delay = TAA_OPT(key_press_guard_ms),
    .accept = {[TAA_KIND_LETTER] = TAA_OPT(exit_alpha), [TAA_KIND_DIRECTION] = TAA_OPT(exit_arrows),
               [TAA_KIND_ROW] = TAA_OPT(exit_number_row), [TAA_KIND_PAD] = TAA_OPT(exit_keypad_digits),
               [TAA_KIND_LANGUAGE] = TAA_OPT(exit_language)},
#if DT_PROP_LEN_OR(TAA_SENSOR_NODE, exit_extra_keycodes, 0)
    .length = ARRAY_SIZE(additional), .extra = additional,
#endif
};

static struct taa_tracker session;
static uint64_t lease_id;
#ifdef TAA_EXIT_MODE_POSITION
static unsigned position_dispatches;
#endif
static K_MUTEX_DEFINE(taa_serial);
static void taa_layer_work_cb(struct k_work *unused) { taa_handle_sample((struct taa_sample){.what = TAA_SIGNAL_SERVICE}); }
static K_WORK_DELAYABLE_DEFINE(taa_alarm_work, taa_layer_work_cb);

extern __typeof__(zmk_keymap_layer_activate) __real_zmk_keymap_layer_activate;
extern __typeof__(zmk_behavior_invoke_binding) __real_zmk_behavior_invoke_binding;

static void schedule_activation(void) {
#ifdef TAA_EXIT_MODE_POSITION
    if (position_dispatches) return;
#endif
    k_work_reschedule(&taa_alarm_work, K_NO_WAIT);
}

static void schedule_expiry(void) {
    if (profile.idle && !session.held) {
        k_work_reschedule(&taa_alarm_work, K_MSEC(MAX(session.end - k_uptime_get(), 0)));
    }
}

/* Do not hold taa_serial across a behavior. Its callbacks may end this
 * lease, start a different one or advance the deadline independently. */
struct taa_press taa_begin_mouse_layer_press(unsigned layer) {
    struct taa_press press = {0};
    if (!profile.idle || !TAA_OPT(extend_on_mouse_layer_key) || layer != TAA_TARGET) return press;
    k_mutex_lock(&taa_serial, K_FOREVER);
    if (session.phase == TAA_PHASE_AUTO_OWNED && zmk_keymap_layer_active(TAA_TARGET)) {
        press.lease = lease_id;
        press.at = k_uptime_get();
    }
    k_mutex_unlock(&taa_serial);
    return press;
}

void taa_accept_mouse_layer_press(struct taa_press press) {
    if (!profile.idle || !TAA_OPT(extend_on_mouse_layer_key) || !press.lease) return;
    k_mutex_lock(&taa_serial, K_FOREVER);
    if (session.phase == TAA_PHASE_AUTO_OWNED && lease_id == press.lease && zmk_keymap_layer_active(TAA_TARGET)) {
        int64_t deadline = press.at + profile.idle;
        if (deadline > session.end) {
            session.end = deadline;
            schedule_expiry();
        }
    }
    k_mutex_unlock(&taa_serial);
}

void taa_handle_sample(struct taa_sample input) {
    k_mutex_lock(&taa_serial, K_FOREVER);
#ifdef TAA_EXIT_MODE_POSITION
    if (position_dispatches && session.phase == TAA_PHASE_ACTIVATION_PENDING && input.what == TAA_SIGNAL_SERVICE) {
        k_mutex_unlock(&taa_serial);
        return;
    }
#endif
    bool visible = zmk_keymap_layer_active(TAA_TARGET);
    enum taa_action command = taa_advance(&session, &profile, input, k_uptime_get(), visible);
    /* A callback can send another event while the layer changes. Schedule
       from the state left by that callback, never from an earlier snapshot. */
    if (command == TAA_ACTION_ACTIVATE_LAYER) {
        ++lease_id;
        __real_zmk_keymap_layer_activate(TAA_TARGET);
    } else if (command == TAA_ACTION_DEACTIVATE_LAYER) {
        zmk_keymap_layer_deactivate(TAA_TARGET);
    }
    if (session.phase == TAA_PHASE_ACTIVATION_PENDING) {
        schedule_activation();
    } else if (session.phase == TAA_PHASE_AUTO_OWNED) {
        schedule_expiry();
    }
    k_mutex_unlock(&taa_serial);
}

#ifdef TAA_EXIT_MODE_POSITION
/* Protect the keymap's layer snapshot without holding the mutex over any
 * downstream behavior. A captured event ends this scope; replay opens another. */
void taa_begin_position_dispatch(void) {
    k_mutex_lock(&taa_serial, K_FOREVER);
    ++position_dispatches;
    if (session.phase != TAA_PHASE_MONITORING) taa_handle_sample((struct taa_sample){.what = TAA_SIGNAL_EXIT_MATCH});
    k_mutex_unlock(&taa_serial);
}

void taa_end_position_dispatch(void) {
    k_mutex_lock(&taa_serial, K_FOREVER);
    if (--position_dispatches == 0 && session.phase == TAA_PHASE_ACTIVATION_PENDING) {
        schedule_activation();
    }
    k_mutex_unlock(&taa_serial);
}
#endif

/* In stock ZMK a repeated layer-on call can be silent. */
int __wrap_zmk_keymap_layer_activate(zmk_keymap_layer_id_t id) {
    if (id != TAA_TARGET) return __real_zmk_keymap_layer_activate(id);
    k_mutex_lock(&taa_serial, K_FOREVER);
    taa_handle_sample((struct taa_sample){.what = TAA_SIGNAL_DISOWN});
    int result = __real_zmk_keymap_layer_activate(id);
    k_mutex_unlock(&taa_serial);
    return result;
}

static int taa_handle_state_changed(const zmk_event_t *event) {
    const struct zmk_layer_state_changed *edge = as_zmk_layer_state_changed(event);
    const struct zmk_keycode_state_changed *press = as_zmk_keycode_state_changed(event);
    if (edge && edge->layer == TAA_TARGET && !edge->state) taa_handle_sample((struct taa_sample){.what = TAA_SIGNAL_DISOWN});
    if (press && press->state) taa_handle_sample((struct taa_sample){.what = TAA_SIGNAL_KEYCODE_PRESS});
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(typing_watch, taa_handle_state_changed);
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
        if (!direct && !(TAA_OPT(exit_language_indirect) && profile.accept[TAA_KIND_LANGUAGE] &&
                         taa_language_usage((uint16_t)slot->param1))) {
            return __real_zmk_behavior_invoke_binding(slot, source, down);
        }
        const struct device *dev = zmk_behavior_get_binding(slot->behavior_dev);
        if (TAA_EXIT_MODE_KEYCODE && dev == DEVICE_DT_GET(DT_NODELABEL(kp))) {
            uint8_t mods = zmk_hid_get_keyboard_report()->body.modifiers;
            mods |= zmk_hid_get_explicit_mods();
            struct zmk_behavior_binding first = *slot;
            if (taa_is_exit_keycode(&profile, first.param1, mods)) {
                taa_handle_sample((struct taa_sample){.what = TAA_SIGNAL_EXIT_MATCH});
                return __real_zmk_behavior_invoke_binding(&first, source, true);
            }
        }
        /* Standard &none consumes the press with success but performs no action. */
        if (direct && dev && dev != DEVICE_DT_GET_OR_NULL(DT_NODELABEL(none))) {
            press = taa_begin_mouse_layer_press(source.layer);
        }
    }
    int result = __real_zmk_behavior_invoke_binding(slot, source, down);
    if (result == 0 && press.lease) taa_accept_mouse_layer_press(press);
    return result;
}
