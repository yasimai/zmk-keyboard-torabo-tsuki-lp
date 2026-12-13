/* The state machine's output is never sent directly (echo mode). It
 * accumulates in this scratch buffer while azik_sm_feed /
 * azik_sm_flush run; the caller then decides what the host still
 * needs to see. One feed emits at most a literal flush (<= 4 chars)
 * plus one expansion (<= 5 chars). */
static char azik_scratch[16];
static size_t azik_scratch_len;

static void azik_emit_char(void *user, char ch) {
    (void)user;
    if (azik_scratch_len < sizeof(azik_scratch) - 1) {
        azik_scratch[azik_scratch_len++] = ch;
        azik_scratch[azik_scratch_len] = '\0';
    }
}

/* One real keystroke (press + release) to the host. */
static void azik_send_char(char ch) {
    uint32_t encoded;
    if (!azik_char_to_encoded(ch, &encoded)) {
        LOG_WRN("azik: no keycode for output char '%c'", ch);
        return;
    }
    raise_zmk_keycode_state_changed_from_encoded(encoded, true, k_uptime_get());
    raise_zmk_keycode_state_changed_from_encoded(encoded, false, k_uptime_get());
}

static void azik_send_bspc(void) {
    raise_zmk_keycode_state_changed_from_encoded(BSPC, true, k_uptime_get());
    raise_zmk_keycode_state_changed_from_encoded(BSPC, false, k_uptime_get());
}

/* Flush under the echo design: the pending chars are already on the
 * host literally, which is exactly what a flush would send, so the
 * accumulated output is simply discarded. */
static void azik_flush_echoed(void) {
    azik_scratch_len = 0;
    azik_scratch[0] = '\0';
    azik_sm_flush(&azik_state);
    azik_scratch_len = 0;
    azik_scratch[0] = '\0';
}

/* Input side: binding parameter -> AZIK character, or '\0' if the key
 * does not participate in AZIK sequences. Assumes an unmodified
 * keyboard-page keycode (callers check modifiers first). */
static char azik_keycode_to_char(uint32_t encoded) {
    if (ZMK_HID_USAGE_PAGE(encoded) != HID_USAGE_KEY) {
        return '\0';
    }
    uint32_t id = ZMK_HID_USAGE_ID(encoded);
    if (id >= ZMK_HID_USAGE_ID(A) && id <= ZMK_HID_USAGE_ID(Z)) {
        return (char)('a' + (id - ZMK_HID_USAGE_ID(A)));
    }
    if (id == ZMK_HID_USAGE_ID(SEMI)) {
        return ';';
    }
    if (id == ZMK_HID_USAGE_ID(SQT)) {
        return '\'';
    }
    if (id == ZMK_HID_USAGE_ID(COMMA)) {
        return ',';
    }
    if (id == ZMK_HID_USAGE_ID(DOT)) {
        return '.';
    }
    if (id == ZMK_HID_USAGE_ID(MINUS)) {
        return '-';
    }
    return '\0';
}

/* ------------------------------------------------------------------ */
/* Enable / disable                                                    */
/* ------------------------------------------------------------------ */

bool azik_behavior_is_enabled(void) {
    return azik_enabled_state;
}

void azik_behavior_set_enabled(bool enabled) {
    if (azik_enabled_state && !enabled) {
        /* Pending consonants were typed for the iPhone IME; sending
         * them to the new host would be garbage. Drop silently. */
        azik_sm_clear(&azik_state);
    }
    azik_enabled_state = enabled;
    LOG_DBG("azik: %s", enabled ? "enabled" : "disabled");
}

void azik_behavior_recompute(void) {
    struct zmk_endpoint_instance selected = zmk_endpoints_selected();
    bool should_enable =
        selected.transport == ZMK_TRANSPORT_BLE &&
        selected.ble.profile_index == CONFIG_ZMK_BEHAVIOR_AZIK_IPHONE_PROFILE;
    if (should_enable != azik_enabled_state) {
        azik_behavior_set_enabled(should_enable);
    }
}

#include "behavior_azik_part4.inc"
