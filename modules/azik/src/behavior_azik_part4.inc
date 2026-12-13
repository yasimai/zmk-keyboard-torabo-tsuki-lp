static bool azik_is_consonant(char c) {
    return c >= 'a' && c <= 'z' && !azik_is_vowel(c);
}

/* Length of the longest canonical syllable that is a prefix of
 * s[0..n), or 0. */
static size_t azik_longest_syllable_prefix(const char *s, size_t n) {
    size_t best = 0;
    for (size_t i = 0; i < ARRAY_SIZE(azik_canonical_syllables); i++) {
        size_t len = strlen(azik_canonical_syllables[i]);
        if (len <= n && len > best &&
            strncmp(s, azik_canonical_syllables[i], len) == 0) {
            best = len;
        }
    }
    return best;
}

/* True if s[0..n) is a proper prefix of some canonical syllable. */
static bool azik_syllable_is_proper_prefix(const char *s, size_t n) {
    for (size_t i = 0; i < ARRAY_SIZE(azik_canonical_syllables); i++) {
        size_t len = strlen(azik_canonical_syllables[i]);
        if (len > n && strncmp(azik_canonical_syllables[i], s, n) == 0) {
            return true;
        }
    }
    return false;
}

/* Find the leftmost conversion the host IME would apply inside the
 * pending romaji run s[0..n): the n-rule, sokuon (only once the
 * following syllable is complete), or a syllable. Returns the
 * offset of the conversion and sets *consumed to how many chars it
 * eats, or -1 when the run converts no further. Everything before
 * the returned offset stays raw on the host but is stranded in
 * front of the converted segment, i.e. no longer part of the
 * trailing run. */
static int azik_tail_find_conversion(const char *s, size_t n, size_t *consumed) {
    for (size_t o = 0; o < n; o++) {
        if (s[o] == 'n' && o + 1 < n) {
            char next = s[o + 1];
            if (next == 'n' || (azik_is_consonant(next) && next != 'y')) {
                *consumed = 1;
                return (int)o;
            }
        }
        if (o + 1 < n && s[o] == s[o + 1] && azik_is_consonant(s[o]) && s[o] != 'n') {
            size_t rest = azik_longest_syllable_prefix(s + o + 1, n - o - 1);
            if (rest > 0 &&
                (o + 1 + rest < n ||
                 !azik_syllable_is_proper_prefix(s + o + 1, rest))) {
                *consumed = 1;
                return (int)o;
            }
        }
        size_t len = azik_longest_syllable_prefix(s + o, n - o);
        if (len > 0 &&
            (o + len < n || !azik_syllable_is_proper_prefix(s + o, len))) {
            *consumed = len;
            return (int)o;
        }
    }
    return -1;
}

/* Note one char sent to the host. Non-letters commit the host's
 * composition, so they clear the tail. */
static void azik_host_tail_note_char(char ch) {
    if (ch < 'a' || ch > 'z') {
        azik_host_tail_len = 0;
        azik_host_tail[0] = '\0';
        return;
    }
    if (azik_host_tail_len < sizeof(azik_host_tail) - 1) {
        azik_host_tail[azik_host_tail_len++] = ch;
        azik_host_tail[azik_host_tail_len] = '\0';
    }
    for (;;) {
        size_t consumed = 0;
        int offset = azik_tail_find_conversion(azik_host_tail, azik_host_tail_len, &consumed);
        if (offset < 0) {
            return;
        }
        size_t cut = (size_t)offset + consumed;
        memmove(azik_host_tail, azik_host_tail + cut, azik_host_tail_len - cut);
        azik_host_tail_len -= cut;
        azik_host_tail[azik_host_tail_len] = '\0';
    }
}

/* Note one backspace sent to the host: it deletes the last char of
 * the trailing run, if any (segment deletion is not tracked; the
 * tail is empty in that case by construction). */
static void azik_host_tail_note_bspc(void) {
    if (azik_host_tail_len > 0) {
        azik_host_tail[--azik_host_tail_len] = '\0';
    }
}

/* ------------------------------------------------------------------ */
/* Keycode <-> character mapping                                       */
/* ------------------------------------------------------------------ */


#include "behavior_azik_part5.inc"
