/*
 * segment (shi) at once, so one backspace then deleted the whole
 * segment instead of one romaji char (si came out as hi). Never
 * let a char that can complete a host-side syllable reach the host
 * before its resolution is known. The second attempt echoed
 * consonants unconditionally and broke on the pending-"n" commit
 * above. This design was validated on the host against an IME
 * model with segment-deletion semantics: all 543 entries, all
 * 1–3 char inputs over the input alphabet and 20,000 random
 * backspace-mixed sequences produce exactly the buffered mode's
 * final text.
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

#include "behavior_azik_part3.inc"

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
