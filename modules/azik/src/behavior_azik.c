/*
 * Copyright (c) 2026 Yasuhiro Imai
 * SPDX-License-Identifier: MIT
 *
 * AZIK expansion behavior for ZMK (written against ZMK v0.3 APIs).
 *
 * Bind a key as `&azik <KEY>` instead of `&kp <KEY>`. While AZIK is
 * enabled (selected endpoint = BLE profile
 * CONFIG_ZMK_BEHAVIOR_AZIK_IPHONE_PROFILE, i.e. the iPhone), presses are
 * fed into the AZIK state machine (azik_sm.c) and the expanded standard
 * romaji is sent to the host as synthetic keystrokes. While disabled the
 * behavior is a plain key press, so the same keymap works unchanged on
 * the PC/Mac profiles where ATOK handles AZIK.
 *
 * Special keys:
 *  - `&azik BSPC`: backspace is consumed by the state machine while it
 *    holds a pending consonant (drops one buffered char, host sees
 *    nothing); with an empty buffer it behaves as a normal backspace.
 *  - Any press with modifiers (explicit mods held, or implicit mods in
 *    the binding such as `&azik LS(A)`) flushes the buffer literally and
 *    passes the key through untouched.
 *  - Any other keycode bound through &azik that has no AZIK character
 *    also flushes and passes through.
 *
 * State is module-global on purpose: exactly one `zmk,behavior-azik`
 * node is expected in the keymap, and every &azik binding shares the
 * one state machine (the buffer must span keys, e.g. K then A).
 *
 * Hold-tap keys (F = layer-tap, Z = mod-tap on the torabo-tsuki
 * keymap) are routed through &azik too, via custom hold-taps whose
 * tap binding is &azik (bindings = <&mo>, <&azik> / <&kp>, <&azik>),
 * so entries with f/z as a non-initial character (e.g. "kz" -> kann)
 * expand like any other. Space/Enter layer-taps use the same trick,
 * which also flushes a pending buffer before the tap is sent.
 */
#define DT_DRV_COMPAT zmk_behavior_azik

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>

#include <zmk/behavior.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/hid.h>
#include <zmk/keys.h>

#include <zmk_behavior_azik/azik_internal.h>
#include <zmk_behavior_azik/azik_sm.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

/* ------------------------------------------------------------------ */
/* Shared state                                                        */
/* ------------------------------------------------------------------ */

static struct azik_sm azik_state;
static bool azik_enabled_state;
static bool azik_state_initialized;

/* Encoded keycodes whose press was forwarded to the host directly
 * (passthrough path); their releases must be forwarded too. Realistic
 * worst case is a handful (a modifier chord plus a couple of keys). */
#define AZIK_MAX_DIRECT_KEYS 6
static uint32_t azik_direct_keys[AZIK_MAX_DIRECT_KEYS];
static size_t azik_direct_count;

static void azik_direct_mark(uint32_t encoded) {
    if (azik_direct_count < AZIK_MAX_DIRECT_KEYS) {
        azik_direct_keys[azik_direct_count++] = encoded;
    } else {
        LOG_WRN("azik: direct key table full, release of 0x%08X may be "
                "swallowed",
                encoded);
    }
}
#include "behavior_azik_part2.inc"

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
