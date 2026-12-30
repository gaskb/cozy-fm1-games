# Power-Fail-Safe Flash Persistence & Rollback

Cozy FM-1 Games persists arcade high scores (`arcade_save_t`, 68 B) and global preferences (`arcade_prefs_t`, 8 B) in internal SPI NOR flash using a two-copy power-fail-safe journal (`firmware/src/arcade_flash_journal.h`).

## Sector Allocation Across All Four Models

No protected flash regions (`head`, `BTIF`, `USRTRIM`, `USR`, `key_mac`) are touched. Both backup sectors live inside the existing `NBLOB` store allow-list verified by `FL_GUARD` and `tests/smk_flash_test.c`.

| Record | Copy | FM-1 | SMK-37 Pro / Elite / MKE-P37 | Format |
| --- | --- | --- | --- | --- |
| High scores | Primary A | `0xFC000` (`SETTINGS_AT`) | `0x9D000` (`SETTINGS_AT`) | Raw `arcade_save_t` (`v0.11.x` compatible) |
| High scores | Backup B | `0xFA000` (`blob 6`) | `0xA4000` (`blob 6`) | `journal_hdr_t` + `arcade_save_t` |
| Preferences | Primary A | `0xF4000` (`blob 0`) | `0x9E000` (`blob 0`) | Raw `arcade_prefs_t` (`v0.11.x` compatible) |
| Preferences | Backup B | `0xF5000` (`blob 1`) | `0x9F000` (`blob 1`) | `journal_hdr_t` + `arcade_prefs_t` |

## Two-Phase Write & Recovery

Writes remain deferred to quiet menu windows with bounded retries (`SCORE_SAVE_MAX_ATTEMPTS = 3`, `PREF_MAX_ATTEMPTS = 3`). Each save executes two phases:

1. **Stage Backup B**: records `magic ("JRN1")`, monotonic `seq`, `prev_crc` (CRC32 of the current valid Primary A payload), `payload_len`, `payload_crc`, and payload into Backup B. If power is lost during erase, data write, or header write of B, **Primary A remains intact**.
2. **Commit Primary A**: writes the raw `v0.11.x`-compatible record into Primary A (header written last). If power is lost during erase, data write, or header write of A, **Backup B holds the complete committed record**.

On boot (`journal_load`):
- **Only A valid**: loads A (covers upgrades from `v0.11.x` and interrupted Phase 1).
- **Only B valid**: recovers from B and schedules a quiet repair write to restore Primary A.
- **Both valid and equal**: loads A with no write needed.
- **Both valid and different**:
  - If `crc32(A) == B.prev_crc`, power was lost between Phase 1 and Phase 2 -> recovers B and schedules Primary A repair.
  - Otherwise, Primary A was modified by an older firmware (e.g. after a downgrade to `v0.11.x`) -> keeps Primary A and schedules Backup B sync.
- **Neither valid**: falls back to legacy `v0.9.5` 13-game score migration (26 B) or defaults.

## Downgrade / Rollback Behavior

Because Primary A always stores the exact `v0.11.x` binary layout, rolling back from `v0.12.0+` to `v0.11.x` preserves both high scores and global preferences without data loss. Any new scores or settings written while running `v0.11.x` are automatically detected and preserved if the user later upgrades back to `v0.12.0+`.
