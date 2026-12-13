/*
 * Copyright (c) 2026 Yasuhiro Imai
 * SPDX-License-Identifier: MIT
 *
 * AZIK expansion behavior for ZMK (written against ZMK v0.3 APIs).
 *
 * Bind a key as `&azik <KEY>` instead of `&kp <KEY>`. While AZIK is
 * enabled (selected endpoint = BLE profile
 * CONFIG_ZMK_BEHAVIOR_AZIK_IPHONE_PROFILE, i.e. the iPhone), presses are
 * fed into the AZIK state machine (azik_sm.c) and the expanded standard
 * romaji is sent to the host as synthetic keystrokes. While disabled the
 * behavior is a plain key press, so the same keymap works unchanged on
 * the PC/Mac profiles where ATOK handles AZIK.
 *
 * Special keys:
 *  - `&azik BSPC`: if the state machine's last buffered char was
 *    echoed to the host, the backspace is forwarded (and drops that
 *    char on the host); if it was held (see below), the backspace
 *    is consumed silently, exactly as in buffered mode. With an
 *    empty buffer the backspace is forwarded as usual.
 *  - Any press with modifiers (explicit mods held, or implicit mods in
 *    the binding such as `&azik LS(A)`) flushes the buffer literally and
 *    passes the key through untouched.
 *  - Any other keycode bound through &azik that has no AZIK character
 *    also flushes and passes through.
 *
 * State is module-global on purpose: exactly one `zmk,behavior-azik`
 * node is expected in the keymap, and every &azik binding shares the
 * one state machine (the buffer must span keys, e.g. K then A).
 *
 * Hold-tap keys (F = layer-tap, Z = mod-tap on the torabo-tsuki
 * keymap) are routed through &azik too, via custom hold-taps whose
 * tap binding is &azik (bindings = <&mo>, <&azik> / <&kp>, <&azik>),
 * so entries with f/z as a non-initial character (e.g. "kz" -> kann)
 * expand like any other. Space/Enter layer-taps use the same trick,
 * which also flushes a pending buffer before the tap is sent.
 *
 * Consonant echo (third design; the two failures are documented at
 * the end): the state machine's pending buffer only ever holds
 * consonants (the table has no vowel-ending prefix; verified
 * exhaustively on the host), and a Japanese IME keeps pending
 * consonants as literal romaji in its composition, where they can
 * be backspaced away one char at a time. So buffer chars are echoed
 * to the host the moment they are typed, giving immediate feedback.
 * Vowels are never echoed: a vowel always resolves the pending
 * unit. On resolution, if the emitted text is exactly what was
 * typed (buffer + the new char, e.g. ka -> ka, nn -> nn) and the
 * buffer was fully echoed, the new char is simply sent and the
 * host's own romaji conversion produces the kana from the echoed
 * consonants — no correction at all. Otherwise (ti -> chi,
 * ds -> desu) the echoed consonants are backspaced away while they
 * are still literal, the expansion is sent, and the new pending
 * buffer is echoed.
 *
 * One consonant is not always safe to echo: when the host's
 * pending romaji tail is exactly "n" (e.g. right after an expansion
 * ending in ん), an echoed consonant makes the host commit that n
 * to ん at once — even if the consonant is later consumed by an
 * entry whose output starts with a vowel (wu -> u after ...nn
 * would yield んう instead of ぬ). Such chars are held (not
 * echoed) until they resolve. The firmware therefore tracks the
 * host's trailing unconverted romaji run with a small canonical
 * romaji reducer fed by every char it sends. Held chars are a
 * suffix of the buffer: a flush sends that suffix (the echoed
 * prefix is already on the host, which is exactly what a flush
 * would send), and a backspace on a held char is consumed.
 *
 * The first echo attempt echoed every char, vowels included, and
 * reconciled afterwards by character count. That broke on the real
 * IME: it converts an echoed vowel-final span (si) into a kana
 */

#include "behavior_azik_part2.inc"
