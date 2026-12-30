/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"

/* A separate CRC-protected blob keeps the v2 score sector compatible with
 * previous releases and prevents preference changes from erasing high scores. */
#define PREF_BLOB_SLOT 0u
#define PREF_VERSION 1u
#define PREF_VOLUME_MAX 10u
#define PREF_CATEGORY_SETTLE_MS 5000u
#define PREF_RETRY_MS 1000u
#define PREF_MAX_ATTEMPTS 3u

enum { PREF_ROTARY_BOTH, PREF_ROTARY_KNOB1, PREF_ROTARY_SELECT, PREF_ROTARY_COUNT };

typedef struct {
    uint8_t version, music_level, sfx_level;
    uint8_t music_on, sfx_on, rotary, led_dim, category;
} arcade_prefs_t;
_Static_assert(sizeof(arcade_prefs_t) == 8u, "persistent preference format");
_Static_assert(PREF_BLOB_SLOT < NBLOB, "preferences outside the blob store");

#define PREF_DEFAULT_VALUES { PREF_VERSION, PREF_VOLUME_MAX, PREF_VOLUME_MAX, 1u, 1u, PREF_ROTARY_BOTH, 0u, CAT_ALL }
static const arcade_prefs_t PREF_DEFAULTS = PREF_DEFAULT_VALUES;
static arcade_prefs_t prefs = PREF_DEFAULT_VALUES;
#undef PREF_DEFAULT_VALUES
static arcade_prefs_t prefs_saved;
static uint8_t prefs_dirty, prefs_attempts, prefs_write_failed;
static uint32_t prefs_changed_ms, prefs_settle_ms, prefs_attempt_ms;

/* The audio ISR snapshots these Q8 gains once per block. */
static volatile uint16_t prefs_music_gain = 256u, prefs_sfx_gain = 256u;

static void prefs_apply(void)
{
    uint16_t music = prefs.music_on ? (uint16_t)((prefs.music_level * 256u + 5u) / PREF_VOLUME_MAX) : 0u;
    uint16_t sfx = prefs.sfx_on ? (uint16_t)((prefs.sfx_level * 256u + 5u) / PREF_VOLUME_MAX) : 0u;
    fm1_irq_off();
    prefs_music_gain = music;
    prefs_sfx_gain = sfx;
    fm1_irq_on();
#if !BOARD_SMK37
    fm1_led_set_dim(prefs.led_dim);
#endif
}

static void prefs_load(void)
{
    uint8_t needs_repair = 0u;
    prefs = PREF_DEFAULTS;
    if (journal_load(0u, PREF_BLOB_SLOT, PREF_BACKUP_BLOB, &prefs, sizeof prefs, &needs_repair) ||
        prefs.version != PREF_VERSION) {
        prefs = PREF_DEFAULTS;
        needs_repair = 0u;
    }
    if (prefs.music_level > PREF_VOLUME_MAX) prefs.music_level = PREF_DEFAULTS.music_level;
    if (prefs.sfx_level > PREF_VOLUME_MAX) prefs.sfx_level = PREF_DEFAULTS.sfx_level;
    if (prefs.music_on > 1u) prefs.music_on = PREF_DEFAULTS.music_on;
    if (prefs.sfx_on > 1u) prefs.sfx_on = PREF_DEFAULTS.sfx_on;
    if (prefs.rotary >= PREF_ROTARY_COUNT) prefs.rotary = PREF_DEFAULTS.rotary;
    if (prefs.led_dim > 1u) prefs.led_dim = PREF_DEFAULTS.led_dim;
    if (prefs.category >= NUM_CATS) prefs.category = PREF_DEFAULTS.category;
    prefs_saved = prefs;
    prefs_dirty = needs_repair;
    prefs_attempts = prefs_write_failed = 0u;
    prefs_changed_ms = fm1_ms;
    prefs_settle_ms = 0u;
    prefs_apply();
}

/* Called after an actual user change. Returning to the saved value cancels
 * a pending write, unless a previous failed erase left the disk uncertain. */
static void prefs_changed(uint32_t settle_ms)
{
    prefs_apply();
    prefs_dirty = prefs_write_failed || memcmp(&prefs, &prefs_saved, sizeof prefs) != 0;
    prefs_attempts = 0u;
    prefs_changed_ms = fm1_ms;
    prefs_settle_ms = settle_ms;
}

static void prefs_set_category(uint8_t category)
{
    if (category >= NUM_CATS || prefs.category == category) return;
    prefs.category = category;
    prefs_changed(PREF_CATEGORY_SETTLE_MS);
}

/* Leaving settings commits the edits as one request and can retry a failed
 * write. Calls are coalesced and the main loop permits only quiet menu saves. */
static void prefs_commit(void)
{
    if (!prefs_dirty) return;
    prefs_attempts = 0u;
    prefs_changed_ms = fm1_ms;
    prefs_settle_ms = 0u;
}

static void prefs_defaults(void)
{
    if (memcmp(&prefs, &PREF_DEFAULTS, sizeof prefs) == 0) return;
    prefs = PREF_DEFAULTS;
    prefs_changed(0u);
}

static uint8_t prefs_save_status(void)
{
    if (!prefs_dirty) return 0u;
    return prefs_attempts >= PREF_MAX_ATTEMPTS ? 2u : 1u;
}

static void prefs_flush(void)
{
    if (!prefs_dirty || prefs_attempts >= PREF_MAX_ATTEMPTS) return;
    if ((uint32_t)(fm1_ms - prefs_changed_ms) < prefs_settle_ms) return;
    if (prefs_attempts && (uint32_t)(fm1_ms - prefs_attempt_ms) < PREF_RETRY_MS) return;
    prefs_attempt_ms = fm1_ms;
    if (journal_save(0u, PREF_BLOB_SLOT, PREF_BACKUP_BLOB, &prefs, sizeof prefs) == 0) {
        prefs_saved = prefs;
        prefs_dirty = prefs_attempts = prefs_write_failed = 0u;
    } else {
        prefs_write_failed = 1u;
        prefs_attempts++;
    }
}

/* The game rotary input is configurable; setup and menu always accept both
 * encoders and all existing key/button alternatives remain available. */
static int32_t prefs_game_turn(const arcade_input_t *in)
{
    if (prefs.rotary == PREF_ROTARY_KNOB1) return in->enc_knob[0];
    if (prefs.rotary == PREF_ROTARY_SELECT) return in->enc_select;
    return in->turn;
}
