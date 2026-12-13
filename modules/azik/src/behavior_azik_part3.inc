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
        azik_sm_flush(&azik_state);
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
        azik_sm_flush(&azik_state);
        return azik_forward_press(encoded, event.timestamp);
    }

    if (ZMK_HID_USAGE_PAGE(encoded) == HID_USAGE_KEY &&
        ZMK_HID_USAGE_ID(encoded) == ZMK_HID_USAGE_ID(BSPC)) {
        if (azik_sm_backspace(&azik_state)) {
            return ZMK_BEHAVIOR_OPAQUE; /* consumed by the buffer */
        }
        return azik_forward_press(encoded, event.timestamp);
    }

    char ch = azik_keycode_to_char(encoded);
    if (ch == '\0') {
        azik_sm_flush(&azik_state);
        return azik_forward_press(encoded, event.timestamp);
    }

    azik_sm_feed(&azik_state, ch);
    return ZMK_BEHAVIOR_OPAQUE;
}

#include "behavior_azik_part4.inc"
