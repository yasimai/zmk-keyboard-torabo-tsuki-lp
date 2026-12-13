/*
 * Copyright (c) 2026 Yasuhiro Imai
 * SPDX-License-Identifier: MIT
 *
 * Manual AZIK on/off behavior: `&azik_en 1` enables, `&azik_en 0`
 * disables. Normally AZIK follows the selected BLE profile
 * automatically (see behavior_azik.c); this behavior is the escape
 * hatch for testing and for keymap macros that switch profiles, e.g.
 * bundling with a profile change if the automatic tracking misbehaves
 * on the real device:
 *
 *     bt_iphone: bt-iphone {
 *         compatible = "zmk,behavior-macro";
 *         #binding-cells = <0>;
 *         bindings = <&azik_en 1>, <&bt BT_SEL 0>;
 *     };
 *
 * (Whether macro bindings may carry a one-parameter behavior like
 * &azik_en in ZMK v0.3 is unverified -- see the implementation plan.)
 * Last writer wins: the next profile/endpoint change recomputes the
 * state from the selected endpoint again.
 *
 * LANG key coupling (added after the first on-device test, where
 * English typing on the iPhone profile was mangled by AZIK
 * expansions with no way to switch them off): a listener below
 * watches keycode events for the host input-mode keys --
 *   LANG2 (eisu) press -> AZIK off, so English passes through raw.
 *   LANG1 (kana) press -> recompute from the selected endpoint:
 *                         AZIK back on on the iPhone profile, and a
 *                         no-op on the PC/Mac profiles, where ATOK
 *                         owns the LANG keys.
 * This mirrors how ATOK itself couples its mode to the same keys.
 */
#define DT_DRV_COMPAT zmk_behavior_azik_enable

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>

#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/hid.h>
#include <zmk/keys.h>

#include <zmk_behavior_azik/azik_internal.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int on_azik_enable_binding_pressed(struct zmk_behavior_binding *binding,
                                          struct zmk_behavior_binding_event event) {
    (void)event;
    azik_behavior_set_enabled(binding->param1 != 0);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_azik_enable_binding_released(struct zmk_behavior_binding *binding,
                                           struct zmk_behavior_binding_event event) {
    (void)binding;
    (void)event;
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_azik_enable_driver_api = {
    .binding_pressed = on_azik_enable_binding_pressed,
    .binding_released = on_azik_enable_binding_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

/* ------------------------------------------------------------------ */
/* LANG key coupling                                                   */
/* ------------------------------------------------------------------ */

static int azik_lang_listener(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (ev == NULL || !ev->state || ev->usage_page != HID_USAGE_KEY) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    if (ev->keycode == ZMK_HID_USAGE_ID(LANG2)) {
        azik_behavior_set_enabled(false);
    } else if (ev->keycode == ZMK_HID_USAGE_ID(LANG1)) {
        azik_behavior_recompute();
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(behavior_azik_enable_lang, azik_lang_listener);
ZMK_SUBSCRIPTION(behavior_azik_enable_lang, zmk_keycode_state_changed);

#define AZIK_EN_INST(n)                                                                    \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                        \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,                           \
                            &behavior_azik_enable_driver_api);

DT_INST_FOREACH_STATUS_OKAY(AZIK_EN_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
