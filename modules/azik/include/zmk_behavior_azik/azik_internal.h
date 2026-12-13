/*
 * Copyright (c) 2026 Yasuhiro Imai
 * SPDX-License-Identifier: MIT
 *
 * Internal interface between the two behaviors of this module.
 * Implemented in src/behavior_azik.c, used by src/behavior_azik_enable.c.
 */
#pragma once

#include <stdbool.h>

/* Current effective AZIK state (profile-following, unless overridden
 * manually through the azik-enable behavior). */
bool azik_behavior_is_enabled(void);

/* Manual override (azik-enable behavior). Last writer wins: the next
 * BLE profile / endpoint change recomputes the state from the selected
 * endpoint again. Switching to disabled drops any pending buffer. */
void azik_behavior_set_enabled(bool enabled);

/* Recompute the state from the currently selected endpoint:
 * enabled <=> selected transport is BLE and the active profile index is
 * CONFIG_ZMK_BEHAVIOR_AZIK_IPHONE_PROFILE. */
void azik_behavior_recompute(void);
