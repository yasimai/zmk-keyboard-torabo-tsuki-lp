static int azik_endpoint_listener(const zmk_event_t *eh) {
    (void)eh;
    azik_behavior_recompute();
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(behavior_azik_endpoints, azik_endpoint_listener);
ZMK_SUBSCRIPTION(behavior_azik_endpoints, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(behavior_azik_endpoints, zmk_endpoint_changed);

/* Leaving the base layer with a pending consonant (e.g. holding Space
 * for the number layer mid-syllable) flushes the buffer literally, so
 * the pending keys are not silently merged into the next word. */
static int azik_layer_listener(const zmk_event_t *eh) {
    struct zmk_layer_state_changed *ev = as_zmk_layer_state_changed(eh);
    if (ev != NULL && ev->state && ev->layer != 0 && azik_enabled_state) {
        azik_flush_echoed();
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(behavior_azik_layers, azik_layer_listener);
ZMK_SUBSCRIPTION(behavior_azik_layers, zmk_layer_state_changed);

/* ------------------------------------------------------------------ */
/* Behavior callbacks                                                  */
/* ------------------------------------------------------------------ */

static int azik_forward_press(uint32_t encoded, int64_t timestamp) {
    azik_direct_mark(encoded);
    return raise_zmk_keycode_state_changed_from_encoded(encoded, true, timestamp);
}

static int on_azik_binding_pressed(struct zmk_behavior_binding *binding,
                                   struct zmk_behavior_binding_event event) {
    uint32_t encoded = binding->param1;

    if (!azik_enabled_state) {
        return azik_forward_press(encoded, event.timestamp);
    }

    /* Modified keystrokes never take part in AZIK: flush + passthrough. */
    if (SELECT_MODS(encoded) != 0 || zmk_hid_get_explicit_mods() != 0) {
        azik_flush_echoed();
        return azik_forward_press(encoded, event.timestamp);
    }

    if (ZMK_HID_USAGE_PAGE(encoded) == HID_USAGE_KEY &&
        ZMK_HID_USAGE_ID(encoded) == ZMK_HID_USAGE_ID(BSPC)) {
        /* Echo mode: the pending chars are already on the host, so
         * the backspace must reach the host too; drop the state
         * machine's last buffered char (if any) to stay in sync. */
        azik_sm_backspace(&azik_state);
        return azik_forward_press(encoded, event.timestamp);
    }

    char ch = azik_keycode_to_char(encoded);
    if (ch == '\0') {
        azik_flush_echoed();
        return azik_forward_press(encoded, event.timestamp);
    }

    /* Echo mode: show the typed char at once, run the state machine
     * with its output captured, then reconcile. The echoed span is
     * the pending buffer plus this char; the intended span is what
     * the state machine emitted for any completed unit plus the new
     * pending buffer. Keep their common prefix, backspace the rest
     * of the span away, and send the remainder of the intended
     * text. */
    char span[AZIK_SM_BUFFER_CAPACITY + 2];
    size_t span_len = azik_state.buffer_len;
    memcpy(span, azik_state.buffer, span_len);
    span[span_len++] = ch;
    span[span_len] = '\0';

    azik_send_char(ch);

    azik_scratch_len = 0;
    azik_scratch[0] = '\0';
    azik_sm_feed(&azik_state, ch);

    char intended[20];
    size_t intended_len = azik_scratch_len;
    memcpy(intended, azik_scratch, intended_len);
    memcpy(intended + intended_len, azik_state.buffer, azik_state.buffer_len);
    intended_len += azik_state.buffer_len;
    intended[intended_len] = '\0';

    size_t common = 0;
    while (common < span_len && common < intended_len && span[common] == intended[common]) {
        common++;
    }
    for (size_t i = common; i < span_len; i++) {
        azik_send_bspc();
    }
    for (size_t i = common; i < intended_len; i++) {
        azik_send_char(intended[i]);
    }
    return ZMK_BEHAVIOR_OPAQUE;
}

#include "behavior_azik_part5.inc"
