
/* ------------------------------------------------------------------ */
/* Shared state                                                        */
/* ------------------------------------------------------------------ */

static struct azik_sm azik_state;
static bool azik_enabled_state;
static bool azik_state_initialized;

/* Encoded keycodes whose press was forwarded to the host directly
 * (passthrough path); their releases must be forwarded too. Realistic
 * worst case is a handful (a modifier chord plus a couple of keys). */
#define AZIK_MAX_DIRECT_KEYS 6
static uint32_t azik_direct_keys[AZIK_MAX_DIRECT_KEYS];
static size_t azik_direct_count;

static void azik_direct_mark(uint32_t encoded) {
    if (azik_direct_count < AZIK_MAX_DIRECT_KEYS) {
        azik_direct_keys[azik_direct_count++] = encoded;
    } else {
        LOG_WRN("azik: direct key table full, release of 0x%08X may be "
                "swallowed",
                encoded);
    }
}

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

#include "behavior_azik_part3.inc"
