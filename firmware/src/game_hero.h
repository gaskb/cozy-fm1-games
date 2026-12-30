/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

enum { HR_TITLE = 0, HR_PLAY = 1, HR_PAUSE = 2, HR_RESULTS = 3, HR_CALIB = 4 };

#define HR_MAX_NOTES      24u
#define HR_HIT_Y          192
#define HR_SPAWN_Y        26
#define HR_TRAVEL_FRAMES  (FS * 1400u / 1000u)
#define HR_SPACING_FRAMES (FS * 180u / 1000u)
#define HR_PERFECT_FRAMES (FS * 120u / 1000u)
#define HR_GOOD_FRAMES    (FS * 250u / 1000u)

#define HERO_CAL_BLOB        2u
#define HERO_CAL_BACKUP_BLOB 3u
#define HERO_CAL_MAGIC       0x4843414Cu /* "HCAL" */
#define HERO_CAL_VER         1u
#define HERO_CAL_MIN_MS      (-150)
#define HERO_CAL_MAX_MS      150
#define HERO_CAL_STEP_MS     5
#define HERO_CAL_BEAT_MS     500u

_Static_assert(HERO_CAL_BLOB < NBLOB && HERO_CAL_BACKUP_BLOB < NBLOB, "hero calibration blobs inside NBLOB");
_Static_assert(HERO_CAL_BLOB != PREF_BLOB_SLOT && HERO_CAL_BLOB != PREF_BACKUP_BLOB && HERO_CAL_BLOB != SCORE_BACKUP_BLOB, "distinct blobs");
_Static_assert(HERO_CAL_BACKUP_BLOB != PREF_BLOB_SLOT && HERO_CAL_BACKUP_BLOB != PREF_BACKUP_BLOB && HERO_CAL_BACKUP_BLOB != SCORE_BACKUP_BLOB, "distinct blobs");

typedef struct {
    uint32_t magic;
    uint8_t  version;
    uint8_t  pad;
    int16_t  offset_ms;
} hero_cal_t;
_Static_assert(sizeof(hero_cal_t) == 8u, "hero calibration blob format");

/* Map chromatic pitch class (0=C .. 11=B) to white-key index (0=C .. 6=B) */
static const uint8_t CHROM_TO_WHITE[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
static const uint8_t IS_BLACK[12]       = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
static const char *const WHITE_LBL[7]   = {"C", "D", "E", "F", "G", "A", "B"};

static const uint16_t HR_LANE_COLS[12] = {
    RGB(255, 80, 80),   RGB(255, 130, 50),  RGB(255, 210, 50),  RGB(180, 240, 60),
    RGB(70, 235, 100),  RGB(60, 220, 200),  RGB(60, 170, 255),  RGB(90, 120, 255),
    RGB(160, 90, 255),  RGB(230, 80, 240),  RGB(255, 80, 170),  RGB(255, 120, 120)
};

static struct {
    uint8_t st, high_mode, song_idx, stop_at_end, stream_done, new_hi;
    uint16_t score, combo, max_combo, hits, perfect_hits, good_hits, misses;
    uint8_t judge; /* 0=none, 1=PERFECT, 2=GOOD, 3=MISS */
    uint8_t judge_t;
    int16_t cal_ms;
    int16_t cal_edit_ms;
    uint32_t cal_beat_ms;
    int32_t cal_tap_sum;
    uint8_t cal_tap_cnt;
    uint32_t last_ms;
    const bgm_track_t *track;
    uint32_t stream_idx, next_frame, last_hit_frame, song_end_frame;
    uint8_t has_last_hit;

    struct {
        uint32_t hit_frame;
        int16_t y;
        uint8_t lane;
        uint8_t active;
        uint8_t is_black;
    } notes[HR_MAX_NOTES];

    uint8_t lane_flash[12];
} hr;

static int16_t hr_clamp_cal(int32_t ms)
{
    if (ms < HERO_CAL_MIN_MS) return (int16_t)HERO_CAL_MIN_MS;
    if (ms > HERO_CAL_MAX_MS) return (int16_t)HERO_CAL_MAX_MS;
    return (int16_t)ms;
}

static void hr_cal_load(void)
{
    hero_cal_t cal;
    uint8_t repair = 0u;
    hr.cal_ms = 0;
    if (journal_load(0u, HERO_CAL_BLOB, HERO_CAL_BACKUP_BLOB, &cal, sizeof cal, &repair) == 0 &&
        cal.magic == HERO_CAL_MAGIC && cal.version == HERO_CAL_VER &&
        cal.offset_ms >= HERO_CAL_MIN_MS && cal.offset_ms <= HERO_CAL_MAX_MS) {
        hr.cal_ms = cal.offset_ms;
    }
}

static int hr_cal_save(int16_t offset_ms)
{
    hero_cal_t cal;
    hr.cal_ms = hr_clamp_cal(offset_ms);
    cal.magic = HERO_CAL_MAGIC;
    cal.version = HERO_CAL_VER;
    cal.pad = 0u;
    cal.offset_ms = hr.cal_ms;
    return journal_save(0u, HERO_CAL_BLOB, HERO_CAL_BACKUP_BLOB, &cal, sizeof cal);
}

static uint32_t hr_effective_clock(uint32_t raw_clock)
{
    int32_t delta = ((int32_t)hr.cal_ms * (int32_t)FS) / 1000;
    return (uint32_t)((int32_t)raw_clock - delta);
}

static void hr_fmt_cal(char *dst, int16_t ms)
{
    uint16_t mag = (uint16_t)(ms < 0 ? -ms : ms);
    dst[0] = (ms < 0) ? '-' : '+';
    fmt_num(dst + 1, mag, 3u);
    dst[4] = ' '; dst[5] = 'm'; dst[6] = 's'; dst[7] = 0;
}

static uint8_t hr_accuracy_pct(void)
{
    uint32_t total = (uint32_t)hr.hits + (uint32_t)hr.misses;
    if (total == 0u) return 0u;
    return (uint8_t)(((uint32_t)hr.hits * 100u + total / 2u) / total);
}

static void hr_draw_title(void)
{
    const char *sname = (hr.song_idx == 0u) ? "MAGICAL SOUND SHOWER" :
                        (hr.song_idx == 1u) ? "PASSING BREEZE" : "SPLASH WAVE";
    const char *mname = hr.high_mode ? "HIGH (12 KEYS + #/b)" : "BASE (7 WHITE KEYS)";
    char cal_line[24] = "CAL (" UI_BTN_EDIT_LBL "): ";
    char cbuf[8];
    uint32_t p = 0u, k;

    hr_fmt_cal(cbuf, hr.cal_ms);
    while (cal_line[p]) p++;
    for (k = 0u; cbuf[k] && p < sizeof cal_line - 1u; k++) cal_line[p++] = cbuf[k];
    cal_line[p] = 0;

    bgm_set(0u);
    fm1_led_key(BTN_PLAY, 0);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(12, 16, 216, &FONT_L, "SYNTH HERO", RGB(255, 90, 210), 1);
    draw_text_box(12, 56, 216, &FONT_S, "SONG (" UI_KNOB1_LBL "):", RGB(140, 160, 190), 1);
    draw_text_box(12, 74, 216, &FONT_S, sname, RGB(255, 215, 70), 1);
    draw_text_box(12, 102, 216, &FONT_S, "MODE (C / E):", RGB(140, 160, 190), 1);
    draw_text_box(12, 120, 216, &FONT_S, mname, RGB(110, 255, 140), 1);
    draw_text_box(12, 148, 216, &FONT_S, cal_line, RGB(120, 225, 255), 1);
    draw_text_box(12, 174, 216, &FONT_S, UI_BACK_HINT, RGB(130, 140, 160), 1);
    draw_text_box(12, 202, 216, &FONT_S, "PRESS PLAY TO ROCK!", RGB(255, 255, 255), 1);
}

static void hr_draw_calib(void)
{
    char obuf[16] = "OFFSET: ";
    char cbuf[8];
    int32_t bar_x, marker_x;
    uint32_t p = 8u, k;

    hr_fmt_cal(cbuf, hr.cal_edit_ms);
    for (k = 0u; cbuf[k] && p < sizeof obuf - 1u; k++) obuf[p++] = cbuf[k];
    obuf[p] = 0;

    lcd_fill(0, 0, 240, 240, RGB(10, 12, 22));
    draw_text_box(12, 18, 216, &FONT_S, "LATENCY CALIBRATION", RGB(255, 215, 70), 1);
    draw_text_box(12, 52, 216, &FONT_S, obuf, RGB(110, 255, 140), 1);

    /* Visual slider -150..+150 ms */
    bar_x = 20;
    lcd_fill((uint32_t)bar_x, 88u, 200u, 8u, RGB(45, 52, 74));
    lcd_fill(119u, 82u, 2u, 20u, RGB(180, 190, 210));
    marker_x = 120 + ((int32_t)hr.cal_edit_ms * 96) / HERO_CAL_MAX_MS;
    lcd_fill((uint32_t)(marker_x - 4), 84u, 8u, 16u, RGB(255, 90, 210));

    draw_text_box(12, 118, 216, &FONT_S, UI_KNOB1_LBL "/C-E: +/-5ms", C_WHITE, 1);
    draw_text_box(12, 140, 216, &FONT_S, "KEY F: TAP TO BEAT", RGB(120, 225, 255), 1);
    draw_text_box(12, 162, 216, &FONT_S, "REC: RESET 0ms", RGB(170, 180, 200), 1);
    draw_text_box(12, 194, 216, &FONT_S, "PLAY: SAVE  " UI_BTN_HOME_LBL ": CANCEL", RGB(255, 215, 70), 1);
}

static void hr_draw_results(void)
{
    const char *sname = (hr.song_idx == 0u) ? "MAGICAL SOUND SHOWER" :
                        (hr.song_idx == 1u) ? "PASSING BREEZE" : "SPLASH WAVE";
    char l_scr[16] = "SCORE: 00000";
    char l_acc[18] = "ACCURACY: 000%";
    char l_hm[24]  = "HIT 00000  MISS 00000";
    char l_cmb[18] = "MAX COMBO: 00000";

    bgm_set(0u);
    fm1_led_key(BTN_PLAY, 0);
    arcade_save_when_silent();

    fmt_num(l_scr + 7, hr.score, ARCADE_SCORE_DIGITS);
    fmt_num(l_acc + 10, (uint16_t)hr_accuracy_pct(), 3u);
    fmt_num(l_hm + 4, hr.hits, ARCADE_SCORE_DIGITS);
    fmt_num(l_hm + 16, hr.misses, ARCADE_SCORE_DIGITS);
    fmt_num(l_cmb + 11, hr.max_combo, ARCADE_SCORE_DIGITS);

    lcd_fill(0, 0, 240, 240, RGB(10, 12, 22));
    draw_text_box(12, 16, 216, &FONT_S, "SONG COMPLETE!", RGB(110, 255, 140), 1);
    draw_text_box(12, 38, 216, &FONT_S, sname, RGB(255, 215, 70), 1);
    draw_text_box(12, 70, 216, &FONT_S, l_scr, C_WHITE, 1);
    draw_text_box(12, 94, 216, &FONT_S, l_acc, RGB(120, 225, 255), 1);
    draw_text_box(12, 118, 216, &FONT_S, l_hm, RGB(220, 225, 240), 1);
    draw_text_box(12, 142, 216, &FONT_S, l_cmb, RGB(255, 190, 90), 1);
    if (hr.new_hi) {
        draw_text_box(12, 168, 216, &FONT_S, "NEW HIGH SCORE!", RGB(255, 215, 70), 1);
    }
    draw_text_box(12, 200, 216, &FONT_S, UI_RETRY_HINT, C_WHITE, 1);
}

static void hr_miss(void)
{
    hr.misses = arcade_score_add(hr.misses, 1u);
    hr.combo = 0u;
    hr.judge = 3u;
    hr.judge_t = 10u;
}

/* All timestamps use the ISR's rendered-frame clock (with optional latency offset).
 * Signed differences across uint32_t wrap are safe for the short look-ahead and hit windows. */
static void hr_update_notes(uint32_t now)
{
    uint32_t i;
    uint8_t any_active = 0u;
    for (i = 0u; i < HR_MAX_NOTES; i++) {
        if (hr.notes[i].active && (int32_t)(now - hr.notes[i].hit_frame) > (int32_t)HR_GOOD_FRAMES) {
            hr.notes[i].active = 0u;
            hr_miss();
        }
    }

    /* Schedule upcoming notes, including those before the music starts. */
    while (!hr.stream_done && (int32_t)(hr.next_frame - now) <= (int32_t)HR_TRAVEL_FRAMES) {
        const bgm_ev_t *ev = &hr.track->events[hr.stream_idx];
        uint32_t hit_frame = hr.next_frame;
        hr.stream_idx++;
        if (hr.stream_idx >= hr.track->count) {
            if (hr.stop_at_end) {
                hr.stream_done = 1u;
                hr.song_end_frame = hit_frame + HR_GOOD_FRAMES;
            } else {
                hr.stream_idx = 0u;
                hr.next_frame += (uint32_t)hr.track->events[0].dt * BGM_EVENT_FRAMES;
            }
        } else {
            hr.next_frame += (uint32_t)hr.track->events[hr.stream_idx].dt * BGM_EVENT_FRAMES;
        }

        if (ev->ch != 0u || ev->note == 0u || ev->vel == 0u) continue;
        if (hr.has_last_hit && hit_frame - hr.last_hit_frame < HR_SPACING_FRAMES) continue;
        hr.last_hit_frame = hit_frame;
        hr.has_last_hit = 1u;
        if ((int32_t)(now - hit_frame) > (int32_t)HR_GOOD_FRAMES) {
            hr_miss();
            continue;
        }
        for (i = 0u; i < HR_MAX_NOTES; i++) {
            if (!hr.notes[i].active) {
                uint32_t pc = ev->note % 12u;
                hr.notes[i].active = 1u;
                hr.notes[i].hit_frame = hit_frame;
                hr.notes[i].lane = hr.high_mode ? (uint8_t)pc : CHROM_TO_WHITE[pc];
                hr.notes[i].is_black = hr.high_mode ? IS_BLACK[pc] : 0u;
                break;
            }
        }
    }

    for (i = 0u; i < HR_MAX_NOTES; i++) {
        if (hr.notes[i].active) {
            int32_t elapsed = (int32_t)(now - hr.notes[i].hit_frame);
            hr.notes[i].y = (int16_t)(HR_HIT_Y + elapsed * (HR_HIT_Y - HR_SPAWN_Y) / (int32_t)HR_TRAVEL_FRAMES);
            any_active = 1u;
        }
    }

    if (hr.stop_at_end && hr.stream_done && !any_active &&
        (int32_t)(now - hr.song_end_frame) >= 0) {
        hr.st = HR_RESULTS;
        hr_draw_results();
    }
}

static void hr_draw_frame(void)
{
    uint32_t nlanes = hr.high_mode ? 12u : 7u;
    int32_t lw = hr.high_mode ? 19 : 32;
    int32_t x0 = hr.high_mode ? 6 : 8;
    uint32_t i;
    char hud1[14] = "SCR 00000";
    char hud2[12] = "CMB x00000";

    /* Top half: HUD + falling notes */
    cv_begin(240, 120, RGB(10, 12, 22));
    for (i = 0u; i <= nlanes; i++) {
        cv_rect(x0 + (int32_t)i * lw, 24, 1, 96, RGB(32, 38, 58));
    }
    for (i = 0u; i < HR_MAX_NOTES; i++) {
        if (!hr.notes[i].active || hr.notes[i].y >= 120) continue;
        int32_t nx = x0 + (int32_t)hr.notes[i].lane * lw + 2;
        int32_t ny = hr.notes[i].y;
        uint16_t col = hr.high_mode ? HR_LANE_COLS[hr.notes[i].lane] : HR_LANE_COLS[hr.notes[i].lane * 2u % 12u];
        cv_rect(nx, ny, lw - 3, 10, col);
        if (hr.notes[i].is_black) cv_rect(nx + 2, ny + 2, lw - 7, 6, C_BLACK);
    }

    fmt_num(hud1 + 4, hr.score, ARCADE_SCORE_DIGITS);
    fmt_num(hud2 + 5, hr.combo, ARCADE_SCORE_DIGITS);
    cv_rect(0, 0, 240, 22, C_BLACK);
    cv_text(6, 3, &FONT_S, hud1, C_WHITE);
    cv_text(234 - text_w(&FONT_S, hud2), 3, &FONT_S, hud2, RGB(255, 215, 70));

    if (hr.judge_t > 0u) {
        const char *jt = (hr.judge == 1u) ? "PERFECT!" : (hr.judge == 2u) ? "GOOD" : "MISS";
        uint16_t jc = (hr.judge == 1u) ? RGB(110, 255, 130) : (hr.judge == 2u) ? RGB(255, 220, 70) : RGB(255, 80, 80);
        cv_text(80, 50, &FONT_S, jt, jc);
    }
    cv_blit(0, 0);

    /* Bottom half (y = 120..239): notes + hit line at y=72 (screen 192) + key labels */
    cv_begin(240, 120, RGB(10, 12, 22));
    for (i = 0u; i <= nlanes; i++) {
        cv_rect(x0 + (int32_t)i * lw, 0, 1, 76, RGB(32, 38, 58));
    }
    /* Hit line */
    cv_rect(x0, 72, (int32_t)nlanes * lw, 4, RGB(240, 240, 255));

    for (i = 0u; i < HR_MAX_NOTES; i++) {
        if (!hr.notes[i].active || hr.notes[i].y < 110) continue;
        int32_t nx = x0 + (int32_t)hr.notes[i].lane * lw + 2;
        int32_t ny = hr.notes[i].y - 120;
        uint16_t col = hr.high_mode ? HR_LANE_COLS[hr.notes[i].lane] : HR_LANE_COLS[hr.notes[i].lane * 2u % 12u];
        if (ny >= -10 && ny < 86) {
            cv_rect(nx, ny, lw - 3, 10, col);
            if (hr.notes[i].is_black) cv_rect(nx + 2, ny + 2, lw - 7, 6, C_BLACK);
        }
    }

    /* Key bar at bottom */
    for (i = 0u; i < nlanes; i++) {
        int32_t kx = x0 + (int32_t)i * lw + 1;
        uint16_t col = hr.lane_flash[i] ? RGB(255, 255, 150) :
                       (hr.high_mode && IS_BLACK[i]) ? RGB(35, 40, 55) : RGB(210, 215, 225);
        cv_rect(kx, 80, lw - 2, 36, col);
        if (!hr.high_mode) {
            cv_text(kx + 10, 90, &FONT_S, WHITE_LBL[i], C_BLACK);
        }
    }
    cv_blit(0, 120);
}

/* Both the chart and audio engine consume this same immutable track. */
static void hr_start_track_ex(const bgm_track_t *track, uint8_t stop_at_end)
{
    uint32_t i;
    hr.score = 0u; hr.combo = 0u; hr.max_combo = 0u;
    hr.hits = 0u; hr.perfect_hits = 0u; hr.good_hits = 0u; hr.misses = 0u;
    hr.judge = 0u; hr.judge_t = 0u;
    hr.new_hi = 0u;
    hr.stop_at_end = stop_at_end;
    hr.stream_done = 0u;
    hr.song_end_frame = 0u;
    hr.track = track;
    hr.stream_idx = 0u;
    hr.next_frame = HR_TRAVEL_FRAMES + (uint32_t)track->events[0].dt * BGM_EVENT_FRAMES;
    hr.has_last_hit = 0u;
    hr.last_ms = fm1_ms;
    hr.st = HR_PLAY;
    for (i = 0u; i < HR_MAX_NOTES; i++) hr.notes[i].active = 0u;
    for (i = 0u; i < 12u; i++) hr.lane_flash[i] = 0u;

    fm1_led_key(BTN_PLAY, 1);
    bgm_start((uint8_t)(2u + hr.song_idx), track, HR_TRAVEL_FRAMES);
    hr_update_notes(hr_effective_clock(0u));
    if (hr.st == HR_PLAY) hr_draw_frame();
}

static void hr_start_track(const bgm_track_t *track)
{
    hr_start_track_ex(track, 0u);
}

static void hr_start(void)
{
    hr_start_track_ex(&BGM_TRACKS[hr.song_idx], 1u);
}

static void hr_hit_lane(uint8_t lane, uint32_t now)
{
    uint32_t i;
    int32_t best_d = (int32_t)HR_GOOD_FRAMES + 1;
    int32_t best_i = -1;
    hr.lane_flash[lane] = 4u;

    for (i = 0u; i < HR_MAX_NOTES; i++) {
        int32_t d;
        if (!hr.notes[i].active || hr.notes[i].lane != lane) continue;
        d = (int32_t)(now - hr.notes[i].hit_frame);
        if (d < 0) d = -d;
        if (d < best_d) { best_d = d; best_i = (int32_t)i; }
    }

    if (best_i >= 0) {
        uint32_t points;
        hr.notes[best_i].active = 0u;
        hr.hits = arcade_score_add(hr.hits, 1u);
        hr.combo = arcade_score_add(hr.combo, 1u);
        if (hr.combo > hr.max_combo) hr.max_combo = hr.combo;
        hr.judge = (best_d <= (int32_t)HR_PERFECT_FRAMES) ? 1u : 2u;
        if (hr.judge == 1u) hr.perfect_hits = arcade_score_add(hr.perfect_hits, 1u);
        else hr.good_hits = arcade_score_add(hr.good_hits, 1u);
        hr.judge_t = 12u;
        points = (hr.judge == 1u ? 20u : 10u) + (hr.combo > 30u ? 30u : hr.combo);
        hr.score = arcade_score_add(hr.score, points);
        if (arcade_record_hi(GID_HERO, hr.score)) hr.new_hi = 1u;
    } else {
        hr.combo = 0u;
        hr.judge = 3u;
        hr.judge_t = 10u;
    }
}

static void hero_enter(void)
{
    hr.st = HR_TITLE;
    hr.high_mode = 0u;
    hr.song_idx = 0u;
    hr_cal_load();
    hr_draw_title();
}

static int hero_tick(const arcade_input_t *in)
{
    uint32_t down_btns = in->down_btns, down_keys = in->down_keys;
    int32_t enc_turn = in->turn;
    uint32_t i;

    if (hr.st == HR_CALIB) {
        if (down_btns & (1u << BTN_HOME)) {
            hr.st = HR_TITLE;
            hr_draw_title();
            return 0;
        }
        if (down_btns & (1u << BTN_PLAY)) {
            hr_cal_save(hr.cal_edit_ms);
            sfx_start();
            hr.st = HR_TITLE;
            hr_draw_title();
            return 0;
        }
        if (down_btns & ((1u << BTN_REC) | (1u << BTN_SEL))) {
            hr.cal_edit_ms = 0;
            hr.cal_tap_sum = 0;
            hr.cal_tap_cnt = 0u;
            sfx_turn();
            hr_draw_calib();
            return 0;
        }
        if (enc_turn != 0) {
            hr.cal_edit_ms = hr_clamp_cal((int32_t)hr.cal_edit_ms + enc_turn * HERO_CAL_STEP_MS);
            sfx_turn();
            hr_draw_calib();
        } else if ((down_keys & MASK_KEY_C) || (down_btns & (1u << BTN_OCT_DOWN))) {
            hr.cal_edit_ms = hr_clamp_cal((int32_t)hr.cal_edit_ms - HERO_CAL_STEP_MS);
            sfx_turn();
            hr_draw_calib();
        } else if ((down_keys & MASK_KEY_E) || (down_btns & (1u << BTN_OCT_UP))) {
            hr.cal_edit_ms = hr_clamp_cal((int32_t)hr.cal_edit_ms + HERO_CAL_STEP_MS);
            sfx_turn();
            hr_draw_calib();
        } else if (down_keys & MASK_KEY_F) {
            /* Tap-to-beat: compute signed error relative to nearest 500 ms beat */
            int32_t phase = (int32_t)((fm1_ms - hr.cal_beat_ms) % HERO_CAL_BEAT_MS);
            if (phase > (int32_t)(HERO_CAL_BEAT_MS / 2u)) phase -= (int32_t)HERO_CAL_BEAT_MS;
            hr.cal_tap_sum += phase;
            hr.cal_tap_cnt++;
            hr.cal_edit_ms = hr_clamp_cal((hr.cal_tap_sum / (int32_t)hr.cal_tap_cnt / HERO_CAL_STEP_MS) * HERO_CAL_STEP_MS);
            hr_draw_calib();
        }
        if ((uint32_t)(fm1_ms - hr.cal_beat_ms) >= HERO_CAL_BEAT_MS) {
            hr.cal_beat_ms = fm1_ms;
            sfx_tone(84u, 25u);
        }
        return 0;
    }

    if (down_btns & (1u << BTN_HOME)) {
        bgm_set(0u);
        fm1_led_key(BTN_PLAY, 0);
        return 1;
    }

    if (hr.st == HR_TITLE) {
        if (enc_turn != 0 || (down_keys & (MASK_KEY_UP | MASK_KEY_D))) {
            hr.song_idx = (uint8_t)((hr.song_idx + (enc_turn < 0 ? 2u : 1u)) % 3u);
            sfx_turn();
            hr_draw_title();
        } else if ((down_keys & (MASK_KEY_C | MASK_KEY_E)) || (down_btns & ((1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP)))) {
            hr.high_mode ^= 1u;
            sfx_turn();
            hr_draw_title();
        } else if (down_btns & ((1u << BTN_EDIT) | (1u << BTN_FX))) {
            hr.cal_edit_ms = hr.cal_ms;
            hr.cal_beat_ms = fm1_ms;
            hr.cal_tap_sum = 0;
            hr.cal_tap_cnt = 0u;
            hr.st = HR_CALIB;
            hr_draw_calib();
        } else if (down_btns & (1u << BTN_PLAY)) {
            hr_start();
        }
        return 0;
    }

    if (hr.st == HR_RESULTS) {
        if (down_btns & (1u << BTN_PLAY)) {
            hr_start_track_ex(hr.track, hr.stop_at_end);
        }
        return 0;
    }

    if (down_btns & (1u << BTN_PLAY)) {
        if (hr.st == HR_PLAY) {
            bgm_set_paused(1u);
            hr_update_notes(hr_effective_clock(bgm_clock()));
            if (hr.st == HR_PLAY) {
                hr.st = HR_PAUSE;
                fm1_led_key(BTN_PLAY, 0);
                hr_draw_frame();
                arcade_draw_pause_banner();
            }
        } else if (hr.st == HR_PAUSE) {
            hr.st = HR_PLAY;
            hr.last_ms = fm1_ms;
            fm1_led_key(BTN_PLAY, 1);
            hr_draw_frame();
            bgm_set_paused(0u);
        }
        return 0;
    }
    if (hr.st != HR_PLAY) return 0;

    if (down_keys || (uint32_t)(fm1_ms - hr.last_ms) >= 25u) {
        uint32_t now = hr_effective_clock(bgm_clock());
        hr_update_notes(now);
        if (hr.st != HR_PLAY) return 0;
        /* Check pressed piano keys (key 0 = F3 -> MIDI 53). */
        for (i = 0u; i < 27u; i++) {
            if (down_keys >> i & 1u) {
                uint32_t pc = (53u + i) % 12u;
                uint8_t lane = hr.high_mode ? (uint8_t)pc : CHROM_TO_WHITE[pc];
                hr_hit_lane(lane, now);
            }
        }
        if ((uint32_t)(fm1_ms - hr.last_ms) >= 25u) {
            hr.last_ms = fm1_ms;
            for (i = 0u; i < 12u; i++) if (hr.lane_flash[i]) hr.lane_flash[i]--;
            if (hr.judge_t) hr.judge_t--;
            hr_draw_frame();
        }
    }
    return 0;
}
