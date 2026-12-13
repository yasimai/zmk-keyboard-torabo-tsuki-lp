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
    },
};

static const struct behavior_parameter_metadata_set azik_param_metadata_set[] = {{
    .param1_values = azik_param_values,
    .param1_values_len = ARRAY_SIZE(azik_param_values),
}};

static const struct behavior_parameter_metadata azik_metadata = {
    .sets_len = ARRAY_SIZE(azik_param_metadata_set),
    .sets = azik_param_metadata_set,
};

#endif /* IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA) */

static const struct behavior_driver_api behavior_azik_driver_api = {
    .binding_pressed = on_azik_binding_pressed,
    .binding_released = on_azik_binding_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .parameter_metadata = &azik_metadata,
#endif
};

static int behavior_azik_init(const struct device *dev) {
    (void)dev;
    if (!azik_state_initialized) {
        azik_sm_init(&azik_state, azik_emit_char, NULL);
        azik_state_initialized = true;
        /* Pick up the endpoint that is already selected at boot
         * (ZMK restores the last used endpoint). Later changes are
         * tracked through the endpoint/profile listeners above. */
        azik_behavior_recompute();
    }
    return 0;
}

#define AZIK_INST(n)                                                                       \
    BEHAVIOR_DT_INST_DEFINE(n, behavior_azik_init, NULL, NULL, NULL, POST_KERNEL,          \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_azik_driver_api);

DT_INST_FOREACH_STATUS_OKAY(AZIK_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
