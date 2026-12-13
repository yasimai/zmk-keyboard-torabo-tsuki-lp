/*
 * Copyright (c) 2026 Yasuhiro Imai
 * SPDX-License-Identifier: MIT
 *
 * AZIK expansion state machine: pure C, no Zephyr/ZMK dependencies, so the
 * exact logic that runs in the firmware can be compiled and tested on a
 * host (see tests/test_azik_sm.c).
 *
 * Model (from azik-analysis.md; the ATOK table has no prefix conflicts,
 * i.e. no complete entry is a prefix of another entry):
 *
 *   feed(ch):
 *     candidate = buffer + ch
 *     - candidate is a complete entry  -> emit its romaji output, clear
 *     - candidate is a proper prefix of some entry -> buffer it, emit nothing
 *     - otherwise (mismatch) -> emit the buffered chars literally, clear,
 *       then process ch again from an empty buffer (it always resolves:
 *       every single char is either an entry or a prefix)
 *
 *   backspace():
 *     - buffer non-empty -> drop the last buffered char, consumed (true)
 *     - buffer empty     -> not consumed (false); caller passes BS through
 *
 *   flush(): emit buffered chars literally and clear. Used when a key that
 *   does not participate in AZIK (modifier chord, layer change, ...) is
 *   pressed, so a pending consonant is never silently lost or leaked into
 *   the next word.
 *
 *   clear(): drop the buffer without emitting. Used when AZIK is disabled
 *   (profile switch away from the iPhone): the pending consonants were
 *   meant for the iPhone IME and would be garbage on the new host.
 *
 * Output is delivered one character at a time through the emit callback;
 * the firmware glue turns each character into a keystroke (press+release),
 * the host test appends it to a string.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

/* Longest AZIK input is 4 chars ("xtsu"); one byte of headroom. */
#define AZIK_SM_MAX_INPUT 4
#define AZIK_SM_BUFFER_CAPACITY (AZIK_SM_MAX_INPUT + 1)

typedef void (*azik_sm_emit_fn)(void *user, char ch);

struct azik_sm {
    char buffer[AZIK_SM_BUFFER_CAPACITY];
    size_t buffer_len;
    azik_sm_emit_fn emit;
    void *emit_user;
};

void azik_sm_init(struct azik_sm *sm, azik_sm_emit_fn emit, void *emit_user);

/* Feed one input character (a-z, ';', '\'', and the other single-char
 * table keys such as ',', '.', '-', '!', '?', '[', ']'). */
void azik_sm_feed(struct azik_sm *sm, char ch);

/* Returns true if the backspace was consumed by the state machine. */
bool azik_sm_backspace(struct azik_sm *sm);

void azik_sm_flush(struct azik_sm *sm);
void azik_sm_clear(struct azik_sm *sm);
size_t azik_sm_buffer_len(const struct azik_sm *sm);
