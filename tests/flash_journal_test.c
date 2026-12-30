/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Gas (gaskb) */
/* NOR flash fault-injection tests for arcade_flash_journal.h (FM-1 and SMK-37 flash maps).
 * Simulates a 1 MiB SPI NOR chip (erase sets 0xFF, program clears bits 1->0, header written last
 * as in firmware/src/platform.c) and injects power loss at every erase, data, and header step. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifndef BOARD_SMK37
#define BOARD_SMK37 0
#endif

#include "../firmware/src/store.h"

#define NOR_SIZE (1024u * 1024u)
static uint8_t nor[NOR_SIZE];

enum {
    FAULT_NONE = 0,
    FAULT_ERASE_PARTIAL,
    FAULT_DATA_PARTIAL,
    FAULT_HEADER_PARTIAL
};

static uint32_t fault_target_sector = 0xFFFFFFFFu;
static int fault_mode = FAULT_NONE;

static void nor_reset(void)
{
    memset(nor, 0xFF, sizeof nor);
    fault_target_sector = 0xFFFFFFFFu;
    fault_mode = FAULT_NONE;
}

static uint32_t sim_crc32(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu, k;
    while (n--) {
        c ^= *p++;
        for (k = 0u; k < 8u; k++)
            c = (c & 1u) ? ((c >> 1) ^ 0xEDB88320u) : (c >> 1);
    }
    return ~c;
}

static int nor_erase4k(uint32_t off)
{
    assert((off & 0xFFFu) == 0u);
    assert(FL_GUARD(off, 0x1000u));
    if (off == fault_target_sector && fault_mode == FAULT_ERASE_PARTIAL) {
        /* Interrupted erase leaves sector partially wiped / corrupt. */
        memset(nor + off, 0xFF, 0x800u);
        fault_mode = FAULT_NONE;
        return -5;
    }
    memset(nor + off, 0xFF, 0x1000u);
    return 0;
}

static int nor_write(uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *s = (const uint8_t *)src;
    uint32_t i;
    assert(FL_GUARD(off, n));
    for (i = 0u; i < n; i++)
        nor[off + i] &= s[i];
    return 0;
}

static int area_load(uint32_t at, void *p, uint32_t n)
{
    uint32_t h[3];
    if (n > SECTOR_MAX) return -1;
    memcpy(h, nor + at, sizeof h);
    if (h[0] != STORE_MAGIC || h[1] != n) return -1;
    if (sim_crc32(nor + at + sizeof h, n) != h[2]) return -1;
    memcpy(p, nor + at + sizeof h, n);
    return 0;
}

static int area_save(uint32_t at, const void *p, uint32_t n)
{
    uint32_t h[3] = {STORE_MAGIC, n, 0u};
    const uint8_t *bytes = (const uint8_t *)p;
    if (n > SECTOR_MAX) return -1;
    h[2] = sim_crc32(bytes, n);
    if (nor_erase4k(at) != 0)
        return -1;
    if (at == fault_target_sector && fault_mode == FAULT_DATA_PARTIAL) {
        uint32_t half = n > 1u ? (n / 2u) : 1u;
        nor_write(at + (uint32_t)sizeof h, bytes, half);
        fault_mode = FAULT_NONE;
        return -2;
    }
    nor_write(at + (uint32_t)sizeof h, bytes, n);
    if (at == fault_target_sector && fault_mode == FAULT_HEADER_PARTIAL) {
        /* Write only first 6 bytes of the 12-byte header before power loss. */
        nor_write(at, h, 6u);
        fault_mode = FAULT_NONE;
        return -3;
    }
    nor_write(at, h, (uint32_t)sizeof h);
    return 0;
}

static int settings_load(void *p, uint32_t n) { return area_load(SETTINGS_AT, p, n); }
static int settings_save(const void *p, uint32_t n) { return area_save(SETTINGS_AT, p, n); }
static int blob_load(uint32_t i, void *p, uint32_t n) { return i < NBLOB ? area_load(BLOBS_AT + i * 0x1000u, p, n) : -1; }
static int blob_save(uint32_t i, const void *p, uint32_t n) { return i < NBLOB ? area_save(BLOBS_AT + i * 0x1000u, p, n) : -1; }

#include "../firmware/src/arcade_flash_journal.h"

typedef struct {
    uint32_t version;
    uint16_t hi[32];
} test_save_t;

typedef struct {
    uint8_t version, music_level, sfx_level;
    uint8_t music_on, sfx_on, rotary, led_dim, category;
} test_prefs_t;

static void test_flash_map_guards(void)
{
    uint32_t score_a = SETTINGS_AT;
    uint32_t score_b = BLOBS_AT + SCORE_BACKUP_BLOB * 0x1000u;
    uint32_t pref_a  = BLOBS_AT + 0u * 0x1000u;
    uint32_t pref_b  = BLOBS_AT + PREF_BACKUP_BLOB * 0x1000u;

    assert(FL_GUARD(score_a, 0x1000u));
    assert(FL_GUARD(score_b, 0x1000u));
    assert(FL_GUARD(pref_a, 0x1000u));
    assert(FL_GUARD(pref_b, 0x1000u));
    assert(score_a != score_b && score_a != pref_a && score_a != pref_b);
    assert(score_b != pref_a && score_b != pref_b && pref_a != pref_b);
}

static void test_power_fail_scores(void)
{
    test_save_t v1 = { .version = 2u };
    test_save_t v2 = { .version = 2u };
    test_save_t out;
    uint8_t repair = 0u;
    uint32_t score_b = BLOBS_AT + SCORE_BACKUP_BLOB * 0x1000u;
    int faults[] = { FAULT_ERASE_PARTIAL, FAULT_DATA_PARTIAL, FAULT_HEADER_PARTIAL };
    uint32_t f;

    v1.hi[0] = 100u; v1.hi[3] = 500u;
    v2.hi[0] = 250u; v2.hi[3] = 999u; v2.hi[15] = 4096u;

    /* 1. Interrupted Phase 1 (Backup B) at erase, data, and header -> Primary A (v1) survives */
    for (f = 0u; f < 3u; f++) {
        nor_reset();
        assert(journal_save(1u, 0u, SCORE_BACKUP_BLOB, &v1, sizeof v1) == 0);
        fault_target_sector = score_b;
        fault_mode = faults[f];
        assert(journal_save(1u, 0u, SCORE_BACKUP_BLOB, &v2, sizeof v2) != 0);
        assert(journal_load(1u, 0u, SCORE_BACKUP_BLOB, &out, sizeof out, &repair) == 0);
        assert(memcmp(&out, &v1, sizeof v1) == 0);
    }

    /* 2. Interrupted Phase 2 (Primary A) at erase, data, and header -> Backup B (v2) recovers! */
    for (f = 0u; f < 3u; f++) {
        nor_reset();
        assert(journal_save(1u, 0u, SCORE_BACKUP_BLOB, &v1, sizeof v1) == 0);
        fault_target_sector = SETTINGS_AT;
        fault_mode = faults[f];
        assert(journal_save(1u, 0u, SCORE_BACKUP_BLOB, &v2, sizeof v2) != 0);
        /* Raw v0.11.x read of Primary A fails because A was interrupted */
        assert(settings_load(&out, sizeof out) != 0);
        /* Journal recovers v2 from Backup B and flags needs_repair */
        assert(journal_load(1u, 0u, SCORE_BACKUP_BLOB, &out, sizeof out, &repair) == 0);
        assert(memcmp(&out, &v2, sizeof v2) == 0);
        assert(repair == 1u);
        /* Subsequent quiet save repairs Primary A */
        assert(journal_save(1u, 0u, SCORE_BACKUP_BLOB, &out, sizeof out) == 0);
        assert(settings_load(&out, sizeof out) == 0);
        assert(memcmp(&out, &v2, sizeof v2) == 0);
    }

    /* 3. Interrupted between Phase 1 (B committed with prev_crc=crc(v1)) and Phase 2 (A still v1) */
    nor_reset();
    assert(journal_save(1u, 0u, SCORE_BACKUP_BLOB, &v1, sizeof v1) == 0);
    {
        uint8_t saved_a[0x1000u];
        memcpy(saved_a, nor + SETTINGS_AT, sizeof saved_a);
        assert(journal_save(1u, 0u, SCORE_BACKUP_BLOB, &v2, sizeof v2) == 0);
        /* Restore Primary A to pre-Phase-2 state while leaving Backup B at v2 */
        memcpy(nor + SETTINGS_AT, saved_a, sizeof saved_a);
        assert(journal_load(1u, 0u, SCORE_BACKUP_BLOB, &out, sizeof out, &repair) == 0);
        assert(memcmp(&out, &v2, sizeof v2) == 0);
        assert(repair == 1u);
    }
}

static void test_upgrade_downgrade_and_prefs(void)
{
    test_save_t v11 = { .version = 2u };
    test_save_t v12 = { .version = 2u };
    test_save_t downgrade_edit = { .version = 2u };
    test_save_t out;
    test_prefs_t p1 = { 1u, 8u, 6u, 1u, 1u, 0u, 1u, 2u };
    test_prefs_t p2 = { 1u, 3u, 9u, 0u, 1u, 2u, 0u, 4u };
    test_prefs_t pout;
    uint8_t repair = 0u;
    uint32_t pref_a = BLOBS_AT + 0u * 0x1000u;

    /* Compatible upgrade from v0.11.x (only Primary A populated, Backup B erased) */
    nor_reset();
    v11.hi[1] = 777u;
    assert(settings_save(&v11, sizeof v11) == 0);
    assert(blob_save(0u, &p1, sizeof p1) == 0);
    assert(journal_load(1u, 0u, SCORE_BACKUP_BLOB, &out, sizeof out, &repair) == 0);
    assert(memcmp(&out, &v11, sizeof v11) == 0 && repair == 0u);
    assert(journal_load(0u, 0u, PREF_BACKUP_BLOB, &pout, sizeof pout, &repair) == 0);
    assert(memcmp(&pout, &p1, sizeof p1) == 0 && repair == 0u);

    /* Save in v0.12.0, then verify v0.11.x downgrade reads Primary A directly */
    v12.hi[1] = 888u;
    assert(journal_save(1u, 0u, SCORE_BACKUP_BLOB, &v12, sizeof v12) == 0);
    assert(journal_save(0u, 0u, PREF_BACKUP_BLOB, &p2, sizeof p2) == 0);
    assert(settings_load(&out, sizeof out) == 0 && memcmp(&out, &v12, sizeof v12) == 0);
    assert(blob_load(0u, &pout, sizeof pout) == 0 && memcmp(&pout, &p2, sizeof p2) == 0);

    /* User plays on downgraded v0.11.x (modifies Primary A only) then upgrades back to v0.12.0 */
    downgrade_edit = v12;
    downgrade_edit.hi[1] = 1234u;
    assert(settings_save(&downgrade_edit, sizeof downgrade_edit) == 0);
    assert(journal_load(1u, 0u, SCORE_BACKUP_BLOB, &out, sizeof out, &repair) == 0);
    assert(memcmp(&out, &downgrade_edit, sizeof downgrade_edit) == 0);
    assert(repair == 1u);

    /* Power-fail on preferences Primary A write -> recovers p1/p2 from Backup B */
    fault_target_sector = pref_a;
    fault_mode = FAULT_HEADER_PARTIAL;
    assert(journal_save(0u, 0u, PREF_BACKUP_BLOB, &p1, sizeof p1) != 0);
    assert(blob_load(0u, &pout, sizeof pout) != 0);
    assert(journal_load(0u, 0u, PREF_BACKUP_BLOB, &pout, sizeof pout, &repair) == 0);
    assert(memcmp(&pout, &p1, sizeof p1) == 0 && repair == 1u);
}

int main(void)
{
    test_flash_map_guards();
    test_power_fail_scores();
    test_upgrade_downgrade_and_prefs();
    printf("NOR flash journal fault-injection tests passed (BOARD_SMK37=%d)\n", BOARD_SMK37);
    return 0;
}
