/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Gas (gaskb) */
/* Power-fail-safe two-copy persistence for arcade high scores and preferences.
 *
 * Layout (within the existing store.h allow-list on all 4 models: FM-1, SMK-37 Pro/Elite, MKE-P37):
 *   - High scores: Primary A = SETTINGS_AT (v0.11.x compatible), Backup B = blob SCORE_BACKUP_BLOB (6)
 *   - Preferences: Primary A = blob PREF_BLOB_SLOT (0, v0.11.x compatible), Backup B = blob PREF_BACKUP_BLOB (1)
 *
 * Write protocol (two-phase):
 *   1. Stage new payload in Backup B wrapped in journal_hdr_t (magic, seq, prev_crc, payload_crc).
 *      If power is lost during erase/data/header of B, Primary A remains intact and valid.
 *   2. Commit raw payload in Primary A (exact v0.11.x format for seamless downgrade compatibility).
 *      If power is lost during erase/data/header of A, Backup B holds the complete committed record.
 */
#pragma once
#include <stdint.h>

#define JOURNAL_MAGIC     0x4A524E31u /* "JRN1" */
#define JOURNAL_VER       1u
#define SCORE_BACKUP_BLOB 6u
#define PREF_BACKUP_BLOB  1u
#define JOURNAL_MAX_DATA  128u

_Static_assert(PREF_BACKUP_BLOB < NBLOB, "preference backup blob outside NBLOB");
_Static_assert(SCORE_BACKUP_BLOB < NBLOB, "score backup blob outside NBLOB");
_Static_assert(PREF_BACKUP_BLOB != SCORE_BACKUP_BLOB, "backup blobs must be distinct");

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t seq;
    uint32_t prev_crc;
    uint8_t  has_prev;
    uint8_t  pad[3];
    uint32_t payload_len;
    uint32_t payload_crc;
} journal_hdr_t;
_Static_assert(sizeof(journal_hdr_t) == 28u, "journal header layout");

static uint32_t journal_crc32(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu, k;
    while (n--) {
        c ^= *p++;
        for (k = 0u; k < 8u; k++)
            c = (c & 1u) ? ((c >> 1) ^ 0xEDB88320u) : (c >> 1);
    }
    return ~c;
}

static int journal_read_primary(uint8_t is_settings, uint32_t primary_blob, void *dst, uint32_t len)
{
    return is_settings ? settings_load(dst, len) : blob_load(primary_blob, dst, len);
}

static int journal_write_primary(uint8_t is_settings, uint32_t primary_blob, const void *src, uint32_t len)
{
    return is_settings ? settings_save(src, len) : blob_save(primary_blob, src, len);
}

static int journal_read_backup(uint32_t backup_blob, journal_hdr_t *hdr_out, void *payload_out, uint32_t len)
{
    uint8_t raw[sizeof(journal_hdr_t) + JOURNAL_MAX_DATA];
    journal_hdr_t hdr;
    if (len == 0u || len > JOURNAL_MAX_DATA) return -1;
    if (blob_load(backup_blob, raw, (uint32_t)sizeof(journal_hdr_t) + len) != 0) return -1;
    memcpy(&hdr, raw, sizeof hdr);
    if (hdr.magic != JOURNAL_MAGIC || hdr.version != JOURNAL_VER || hdr.payload_len != len) return -1;
    if (journal_crc32(raw + sizeof hdr, len) != hdr.payload_crc) return -1;
    if (hdr_out) *hdr_out = hdr;
    if (payload_out) memcpy(payload_out, raw + sizeof hdr, len);
    return 0;
}

/* Load a power-fail-safe record from Primary A / Backup B.
 * Returns 0 on success (setting *needs_repair if A and B diverged or A was damaged), -1 if neither is valid. */
static int journal_load(uint8_t is_settings, uint32_t primary_blob, uint32_t backup_blob,
                        void *out, uint32_t len, uint8_t *needs_repair)
{
    uint8_t buf_a[JOURNAL_MAX_DATA];
    uint8_t buf_b[JOURNAL_MAX_DATA];
    journal_hdr_t hdr_b;
    int a_ok, b_ok;

    if (needs_repair) *needs_repair = 0u;
    if (len == 0u || len > JOURNAL_MAX_DATA) return -1;

    a_ok = journal_read_primary(is_settings, primary_blob, buf_a, len) == 0;
    b_ok = journal_read_backup(backup_blob, &hdr_b, buf_b, len) == 0;

    if (a_ok && !b_ok) {
        memcpy(out, buf_a, len);
        return 0;
    }
    if (!a_ok && b_ok) {
        memcpy(out, buf_b, len);
        if (needs_repair) *needs_repair = 1u;
        return 0;
    }
    if (a_ok && b_ok) {
        if (memcmp(buf_a, buf_b, len) == 0) {
            memcpy(out, buf_a, len);
            return 0;
        }
        if (hdr_b.has_prev && journal_crc32(buf_a, len) == hdr_b.prev_crc) {
            /* Interrupted between Phase 1 (backup committed) and Phase 2 (primary rewrite). */
            memcpy(out, buf_b, len);
        } else {
            /* Primary was updated externally (e.g. during a downgrade to v0.11.x): keep Primary. */
            memcpy(out, buf_a, len);
        }
        if (needs_repair) *needs_repair = 1u;
        return 0;
    }
    return -1;
}

/* Two-phase power-fail-safe write: Stage Backup B, then Commit Primary A. */
static int journal_save(uint8_t is_settings, uint32_t primary_blob, uint32_t backup_blob,
                        const void *payload, uint32_t len)
{
    uint8_t prev_buf[JOURNAL_MAX_DATA];
    uint8_t raw[sizeof(journal_hdr_t) + JOURNAL_MAX_DATA];
    journal_hdr_t prev_hdr, hdr;

    if (len == 0u || len > JOURNAL_MAX_DATA) return -1;

    memset(&hdr, 0, sizeof hdr);
    hdr.magic = JOURNAL_MAGIC;
    hdr.version = JOURNAL_VER;
    hdr.seq = (journal_read_backup(backup_blob, &prev_hdr, (void *)0, len) == 0) ? (prev_hdr.seq + 1u) : 1u;
    if (journal_read_primary(is_settings, primary_blob, prev_buf, len) == 0) {
        hdr.prev_crc = journal_crc32(prev_buf, len);
        hdr.has_prev = 1u;
    }
    hdr.payload_len = len;
    hdr.payload_crc = journal_crc32((const uint8_t *)payload, len);

    memcpy(raw, &hdr, sizeof hdr);
    memcpy(raw + sizeof hdr, payload, len);

    /* Phase 1: stage validated backup copy in B (Primary A remains untouched). */
    if (blob_save(backup_blob, raw, (uint32_t)sizeof hdr + len) != 0)
        return -1;

    /* Phase 2: commit v0.11.x-compatible record in Primary A (Backup B protects against power loss). */
    return journal_write_primary(is_settings, primary_blob, payload, len);
}
