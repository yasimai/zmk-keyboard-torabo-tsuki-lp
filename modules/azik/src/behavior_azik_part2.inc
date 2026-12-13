
static bool azik_direct_unmark(uint32_t encoded) {
    for (size_t i = 0; i < azik_direct_count; i++) {
        if (azik_direct_keys[i] == encoded) {
            azik_direct_keys[i] = azik_direct_keys[--azik_direct_count];
            return true;
        }
    }
    return false;
}

/* ------------------------------------------------------------------ */
/* Keycode <-> character mapping                                       */
/* ------------------------------------------------------------------ */

/* Output side: one table character -> one keystroke (press + release). */
static bool azik_char_to_encoded(char ch, uint32_t *encoded) {
    if (ch >= 'a' && ch <= 'z') {
        /* Letter usages are contiguous (A=0x04 .. Z=0x1D). */
        *encoded = ZMK_HID_USAGE(HID_USAGE_KEY,
                                 ZMK_HID_USAGE_ID(A) + (uint32_t)(ch - 'a'));
        return true;
    }
    switch (ch) {
    case '-':
        *encoded = MINUS;
        return true;
    case ',':
        *encoded = COMMA;
        return true;
    case '.':
        *encoded = DOT;
        return true;
    case '[':
        *encoded = LBKT;
        return true;
    case ']':
        *encoded = RBKT;
        return true;
    case '!':
        *encoded = LS(N1);
        return true;
    case '?':
        *encoded = LS(FSLH);
        return true;
    default:
        return false;
    }
}

static void azik_emit_char(void *user, char ch) {
    (void)user;
    uint32_t encoded;
    if (!azik_char_to_encoded(ch, &encoded)) {
        LOG_WRN("azik: no keycode for output char '%c'", ch);
        return;
    }
    raise_zmk_keycode_state_changed_from_encoded(encoded, true, k_uptime_get());
    raise_zmk_keycode_state_changed_from_encoded(encoded, false, k_uptime_get());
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

#include "behavior_azik_part3.inc"
