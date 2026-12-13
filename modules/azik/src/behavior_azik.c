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
 *  - `&azik BSPC`: always forwarded to the host (echo mode puts the
 *    pending consonants on the host, so the host must see the
 *    deletion); the state machine drops its last buffered char, if
 *    any, to stay in sync.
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
 *
 * Echo mode (added after the first on-device test, where the lack of
 * feedback while a consonant was pending felt sluggish): every fed
 * char is sent to the host immediately, so letters appear as they
 * are typed. The state machine's output is captured in a scratch
 * buffer instead of being sent; after each feed the echoed span
 * (pending buffer + the new char) is reconciled against the
 * intended span (emitted output + new pending buffer): the common
 * prefix stays, the rest of the span is backspaced away and the
 * remainder of the intended text is sent. Most units are identity
 * (ka -> ka) and need no correction; differing ones (ti -> chi,
 * ds -> desu) flicker once inside the host IME's composition, which
 * is visually provisional anyway. Flushes emit nothing: the pending
 * chars are already on the host, literally, which is exactly what a
 * flush would have sent.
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

#include "behavior_azik_part2.inc"

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
