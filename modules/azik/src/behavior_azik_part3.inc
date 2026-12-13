
/* ------------------------------------------------------------------ */
/* Shared state                                                        */
/* ------------------------------------------------------------------ */

static struct azik_sm azik_state;
static bool azik_enabled_state;
static bool azik_state_initialized;

/* Host composition tail: the host IME's trailing unconverted
 * romaji run, tracked by feeding every char we send through a
 * canonical romaji reducer (azik_host_tail_note_char below). The
 * echo logic only needs it to know when the tail is exactly "n",
 * but it is maintained in full so backspaces stay in sync. */
static char azik_host_tail[16];
static size_t azik_host_tail_len;

/* How many of the state machine's buffered chars are currently
 * echoed on the host. Echoed chars are always a prefix of the
 * buffer; the remaining suffix is held (see the header comment). */
static size_t azik_echoed_len;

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
/* Host tail tracking (canonical romaji reducer)                       */
/* ------------------------------------------------------------------ */

/* Canonical romaji syllables the host IME accepts, used only to
 * know which prefixes of the sent stream the host has already
 * converted to kana. Includes the x/l small-kana forms and the
 * non-canonical spellings (si, ti, tu, hu, zi) because AZIK
 * expansions and typed identity units can contain the canonical
 * ones and the reducer must never mistake a converted syllable
 * for pending romaji. */
static const char *const azik_canonical_syllables[] = {
    "a", "i", "u", "e", "o",
    "ka", "ki", "ku", "ke", "ko", "kya", "kyu", "kyo",
    "sa", "si", "su", "se", "so", "sha", "shi", "shu", "sho", "she",
    "sya", "syu", "syo",
    "ta", "ti", "tu", "te", "to", "cha", "chi", "chu", "cho", "che",
    "cya", "cyu", "cyo", "tya", "tyu", "tyo",
    "tsa", "tsi", "tsu", "tse", "tso",
    "na", "ni", "nu", "ne", "no", "nya", "nyu", "nyo",
    "ha", "hi", "hu", "fu", "he", "ho", "hya", "hyu", "hyo",
    "fa", "fi", "fe", "fo",
    "ma", "mi", "mu", "me", "mo", "mya", "myu", "myo",
    "ya", "yu", "yo",
    "ra", "ri", "ru", "re", "ro", "rya", "ryu", "ryo",
    "wa", "wo", "wi", "we",
    "ga", "gi", "gu", "ge", "go", "gya", "gyu", "gyo",
    "za", "zi", "zu", "ze", "zo", "ja", "ji", "ju", "jo", "je",
    "jya", "jyu", "jyo", "zya", "zyu", "zyo",
    "da", "di", "du", "de", "do", "dya", "dyu", "dyo",
    "dha", "dhi", "dhu", "dhe", "dho",
    "ba", "bi", "bu", "be", "bo", "bya", "byu", "byo",
    "pa", "pi", "pu", "pe", "po", "pya", "pyu", "pyo",
    "va", "vi", "vu", "ve", "vo",
    "xa", "xi", "xu", "xe", "xo", "xya", "xyu", "xyo", "xtu", "xwa",
    "xka", "xke",
    "la", "li", "lu", "le", "lo", "lya", "lyu", "lyo", "ltu", "lwa",
    "lka", "lke",
};

static bool azik_is_vowel(char c) {
    return c == 'a' || c == 'i' || c == 'u' || c == 'e' || c == 'o';
}


#include "behavior_azik_part4.inc"
