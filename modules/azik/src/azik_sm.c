/*
 * Copyright (c) 2026 Yasuhiro Imai
 * SPDX-License-Identifier: MIT
 *
 * AZIK expansion state machine. See azik_sm.h for the model.
 * The expansion table lives in azik_table.h (generated, sorted by input);
 * lookup is a binary search, prefix detection is a lower_bound probe.
 */
#include <zmk_behavior_azik/azik_sm.h>

#include <string.h>

#include "azik_table.h"

#define AZIK_TABLE_LEN (sizeof(azik_table) / sizeof(azik_table[0]))

/* Index of the first entry whose input is >= key (strcmp order),
 * or AZIK_TABLE_LEN if there is none. */
static size_t azik_lower_bound(const char *key) {
    size_t lo = 0, hi = AZIK_TABLE_LEN;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (strcmp(azik_table[mid].input, key) < 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

/* Exact entry for key, or NULL. */
static const struct azik_table_entry *azik_lookup(const char *key) {
    size_t i = azik_lower_bound(key);
    if (i < AZIK_TABLE_LEN && strcmp(azik_table[i].input, key) == 0) {
        return &azik_table[i];
    }
    return NULL;
}

/* True if key is a proper prefix of at least one entry. In a sorted table
 * the first entry >= key is the only candidate that can start with key. */
static bool azik_is_prefix(const char *key) {
    size_t i = azik_lower_bound(key);
    if (i >= AZIK_TABLE_LEN) {
        return false;
    }
    size_t len = strlen(key);
    return strncmp(azik_table[i].input, key, len) == 0 &&
           azik_table[i].input[len] != '\0';
}

static void azik_emit_str(struct azik_sm *sm, const char *s) {
    for (; *s != '\0'; s++) {
        sm->emit(sm->emit_user, *s);
    }
}

void azik_sm_init(struct azik_sm *sm, azik_sm_emit_fn emit, void *emit_user) {
    sm->buffer_len = 0;
    sm->buffer[0] = '\0';
    sm->emit = emit;
    sm->emit_user = emit_user;
}

void azik_sm_clear(struct azik_sm *sm) {
    sm->buffer_len = 0;
    sm->buffer[0] = '\0';
}

void azik_sm_flush(struct azik_sm *sm) {
    if (sm->buffer_len > 0) {
        azik_emit_str(sm, sm->buffer);
        azik_sm_clear(sm);
    }
}

bool azik_sm_backspace(struct azik_sm *sm) {
    if (sm->buffer_len == 0) {
        return false;
    }
    sm->buffer[--sm->buffer_len] = '\0';
    return true;
}

size_t azik_sm_buffer_len(const struct azik_sm *sm) {
    return sm->buffer_len;
}

void azik_sm_feed(struct azik_sm *sm, char ch) {
    char candidate[AZIK_SM_BUFFER_CAPACITY + 1];

    memcpy(candidate, sm->buffer, sm->buffer_len);
    candidate[sm->buffer_len] = ch;
    candidate[sm->buffer_len + 1] = '\0';

    const struct azik_table_entry *entry = azik_lookup(candidate);
    if (entry != NULL) {
        azik_emit_str(sm, entry->output);
        azik_sm_clear(sm);
        return;
    }

    if (azik_is_prefix(candidate)) {
        /* Buffer one more char. A candidate here is at most
         * AZIK_SM_MAX_INPUT long because no entry is longer than that
         * and only proper prefixes of entries reach this branch. */
        sm->buffer[sm->buffer_len++] = ch;
        sm->buffer[sm->buffer_len] = '\0';
        return;
    }

    /* Mismatch: emit what was buffered literally, then reprocess ch from
     * an empty buffer. Recursion depth is at most 1: from an empty buffer
     * every char is either an entry or a prefix, never a mismatch. */
    azik_sm_flush(sm);
    azik_sm_feed(sm, ch);
}
