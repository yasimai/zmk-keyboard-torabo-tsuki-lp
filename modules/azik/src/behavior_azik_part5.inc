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
    case ';':
        *encoded = SEMI;
        return true;
    case '\'':
        *encoded = SQT;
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

/* The state machine's output accumulates in this scratch buffer
 * while azik_sm_feed / azik_sm_flush run; the caller then decides
 * what the host still needs to see. One feed emits at most a literal
 * flush (<= 4 chars) plus one expansion (<= 5 chars). */
static char azik_scratch[16];
static size_t azik_scratch_len;

static void azik_emit_char(void *user, char ch) {
    (void)user;
    if (azik_scratch_len < sizeof(azik_scratch) - 1) {
        azik_scratch[azik_scratch_len++] = ch;
        azik_scratch[azik_scratch_len] = '\0';
    }
}

/* One real keystroke (press + release) to the host, and a note to
 * the host-tail tracker. */
static void azik_send_char(char ch) {
    uint32_t encoded;
    if (!azik_char_to_encoded(ch, &encoded)) {
        LOG_WRN("azik: no keycode for output char '%c'", ch);
        return;
    }
    raise_zmk_keycode_state_changed_from_encoded(encoded, true, k_uptime_get());
    raise_zmk_keycode_state_changed_from_encoded(encoded, false, k_uptime_get());
    azik_host_tail_note_char(ch);
}

static void azik_send_bspc(void) {
    raise_zmk_keycode_state_changed_from_encoded(BSPC, true, k_uptime_get());
    raise_zmk_keycode_state_changed_from_encoded(BSPC, false, k_uptime_get());
    azik_host_tail_note_bspc();
}

/* Echo the not-yet-echoed suffix of the pending buffer, stopping
 * while the host tail is exactly "n" (see the header comment). */
static void azik_echo_pending(void) {
    while (azik_echoed_len < azik_state.buffer_len) {
        if (azik_host_tail_len == 1 && azik_host_tail[0] == 'n') {
            return;
        }
        azik_send_char(azik_state.buffer[azik_echoed_len]);
        azik_echoed_len++;
    }
}

/* Flush under consonant echo: the echoed prefix of the buffer is
 * already on the host literally, which is exactly what a flush
 * would send; only the held suffix still needs sending. The state
 * machine's own flush output duplicates the buffer, so it is
 * discarded. */
static void azik_flush_echoed(void) {
    for (size_t i = azik_echoed_len; i < azik_state.buffer_len; i++) {
        azik_send_char(azik_state.buffer[i]);
    }
    azik_scratch_len = 0;
    azik_scratch[0] = '\0';
    azik_sm_flush(&azik_state);
    azik_scratch_len = 0;
    azik_scratch[0] = '\0';
    azik_echoed_len = 0;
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

#include "behavior_azik_part6.inc"
