     /*
         * empty buffer, forward as usual. */
        if (azik_state.buffer_len > 0) {
            bool echoed_tail = (azik_echoed_len == azik_state.buffer_len);
            azik_sm_backspace(&azik_state);
            if (!echoed_tail) {
                return ZMK_BEHAVIOR_OPAQUE;
            }
            azik_echoed_len--;
        }
        azik_host_tail_note_bspc();
        return azik_forward_press(encoded, event.timestamp);
    }

    char ch = azik_keycode_to_char(encoded);
    if (ch == '\0') {
        azik_flush_echoed();
        int ret = azik_forward_press(encoded, event.timestamp);
        /* The forwarded key bypasses or commits the composition. */
        azik_host_tail_len = 0;
        azik_host_tail[0] = '\0';
        return ret;
    }

    /* Consonant echo. Invariant between resolutions: the host shows
     * the echoed prefix of the pending buffer as literal romaji,
     * and the tracked host tail matches what the host still holds
     * unconverted. The buffer only ever holds consonants (see the
     * header comment), so every echoed char is safe to backspace
     * 1:1. */
    char pre[AZIK_SM_BUFFER_CAPACITY];
    size_t pre_len = azik_state.buffer_len;
    memcpy(pre, azik_state.buffer, pre_len);
    size_t pre_echoed = azik_echoed_len;

    azik_scratch_len = 0;
    azik_scratch[0] = '\0';
    azik_sm_feed(&azik_state, ch);

    if (azik_scratch_len == 0) {
        /* Still buffering: echo the new buffer char, unless held. */
        azik_echo_pending();
        return ZMK_BEHAVIOR_OPAQUE;
    }

    /* Resolution. If the emitted text is exactly what was typed
     * (pending buffer + this char, e.g. ka -> ka, nn -> nn) and the
     * buffer was fully echoed, just send this char: the host's own
     * romaji conversion turns the echoed consonants plus it into
     * the kana, exactly as in buffered mode, with no correction.
     * The new pending buffer is empty in every such case; echo it
     * anyway to keep the invariant airtight. */
    if (pre_echoed == pre_len &&
        azik_scratch_len == pre_len + 1 &&
        memcmp(azik_scratch, pre, pre_len) == 0 &&
        azik_scratch[pre_len] == ch) {
        azik_send_char(ch);
        azik_echoed_len = 0;
        azik_echo_pending();
        return ZMK_BEHAVIOR_OPAQUE;
    }

    /* Otherwise replace the echoed span while it is still literal:
     * backspace the echoed consonants away, send the expansion,
     * and echo the new pending buffer, if any. */
    for (size_t i = 0; i < pre_echoed; i++) {
        azik_send_bspc();
    }
    for (size_t i = 0; i < azik_scratch_len; i++) {
        azik_send_char(azik_scratch[i]);
    }
    azik_echoed_len = 0;
    azik_echo_pending();
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_azik_binding_released(struct zmk_behavior_binding *binding,
                                    struct zmk_behavior_binding_event event) {
    uint32_t encoded = binding->param1;

    if (azik_direct_unmark(encoded)) {
        return raise_zmk_keycode_state_changed_from_encoded(encoded, false,
                                                            event.timestamp);
    }
    if (!azik_enabled_state) {
        /* Pressed while disabled but the direct table was full, or the
         * state flipped mid-press: forward the release; releasing a key
         * that is not in the HID report is harmless. */
        return raise_zmk_keycode_state_changed_from_encoded(encoded, false,
                                                            event.timestamp);
    }
    /* The press was consumed by the state machine; nothing reached the
     * host, so the release must not either. */
    return ZMK_BEHAVIOR_OPAQUE;
}

#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)

static const struct behavior_parameter_value_metadata azik_param_values[] = {
    {
        .display_name = "Key",
        .type = BEHAVIOR_PARAMETER_VALUE_TYPE_HID_USAGE,

#include "behavior_azik_part8.inc"
