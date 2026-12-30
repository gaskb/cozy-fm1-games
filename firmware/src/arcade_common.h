/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include "arcade_flash_journal.h"

#define MAX_GAMES_SLOTS 32u
#define SAVE_DATA_VER   2u

enum {
    CAT_ALL    = 0,
    CAT_ARCADE = 1,
    CAT_MAZE   = 2,
    CAT_PUZZLE = 3,
    CAT_FM1    = 4,
    NUM_CATS   = 5
};

/* Stable Game IDs (index into save_data.hi[id]). Never renumber existing IDs. */
enum {
    GID_SNAKE    = 0,
    GID_TETRIS   = 1,
    GID_ARKANOID = 2,
    GID_OUTRUN   = 3,
    GID_HERO     = 4,
    GID_FROGGER  = 5,
    GID_GALAGA   = 6,
    GID_PACMAN   = 7,
    GID_DINO     = 8,
    GID_FLAPPY   = 9,
    GID_CIRCUS   = 10,
    GID_LADYBUG  = 11,
    GID_DIGDUG   = 12,
    GID_GORILLAS = 13,
    GID_SIMON    = 14,
    GID_2048     = 15
};

#define MASK_KEY_C   ((1u << 7)  | (1u << 19))
#define MASK_KEY_D   ((1u << 9)  | (1u << 21))
#define MASK_KEY_E   ((1u << 11) | (1u << 23))
#define MASK_KEY_F   ((1u << 12) | (1u << 24))
#define MASK_KEY_UP  ((1u << 8)  | (1u << 10) | (1u << 20) | (1u << 22))
#define MASK_KEY_WHITE_ALL \
    ((1u << 7)  | (1u << 9)  | (1u << 11) | (1u << 12) | \
     (1u << 14) | (1u << 16) | (1u << 18) | \
     (1u << 19) | (1u << 21) | (1u << 23) | (1u << 24) | (1u << 26))

/* Unified per-frame input passed to every game tick */
typedef struct {
    uint32_t down_btns;
    uint32_t held_btns;
    uint32_t down_keys;
    uint32_t held_keys;
    int32_t  enc_select;
    int32_t  enc_algo;
    int32_t  enc_presets;
    int32_t  enc_knob[4];
    int32_t  turn; /* convenience sum: enc_knob[0] + enc_select */
} arcade_input_t;

/* Game descriptor (stored in Flash) */
typedef struct {
    uint8_t id;
    uint8_t cat;
    const char *name;
    uint16_t color;
    uint32_t led_btns;
    uint32_t led_keys;
    void (*enter)(void);
    int  (*tick)(const arcade_input_t *in);
} game_desc_t;

/* Fixed-size persistent save struct: adding new games up to MAX_GAMES_SLOTS
 * keeps sizeof(save_data) constant so user high scores survive firmware updates. */
typedef struct {
    uint32_t version;
    uint16_t hi[MAX_GAMES_SLOTS];
} arcade_save_t;

static arcade_save_t save_data;
static uint8_t scores_dirty = 0u;
static uint8_t scores_flush_req = 0u;
static uint8_t scores_save_attempts = 0u;
static uint32_t scores_last_attempt_ms;

#define SCORE_SAVE_MAX_ATTEMPTS 3u
#define SCORE_SAVE_RETRY_MS 1000u

#define ARCADE_SCORE_MAX 65535u
#define ARCADE_SCORE_DIGITS 5u

/* The on-disk score remains uint16_t. Saturate additions before conversion. */
static uint16_t arcade_score_add(uint16_t score, uint32_t points)
{
    if (points > ARCADE_SCORE_MAX - (uint32_t)score) return (uint16_t)ARCADE_SCORE_MAX;
    return (uint16_t)((uint32_t)score + points);
}

/* Return whether a new record was recorded (for game-specific feedback). */
static int arcade_record_hi(uint8_t gid, uint16_t score)
{
    if (gid >= MAX_GAMES_SLOTS || score <= save_data.hi[gid]) return 0;
    save_data.hi[gid] = score;
    scores_dirty = 1u;
    return 1;
}

/* Request a deferred flash save as soon as the audio is quiet. */
static void arcade_save_when_silent(void)
{
    if (scores_dirty && !scores_flush_req) {
        scores_save_attempts = 0u;
        scores_flush_req = 1u;
    }
}

static void arcade_load_scores(void)
{
    /* v0.9.5 and earlier: 13 uint16_t scores, in this exact order. */
    static const uint8_t legacy_ids[] = {
        GID_SNAKE, GID_TETRIS, GID_ARKANOID, GID_OUTRUN, GID_HERO,
        GID_FROGGER, GID_GALAGA, GID_PACMAN, GID_DINO, GID_FLAPPY,
        GID_CIRCUS, GID_LADYBUG, GID_DIGDUG
    };
    uint16_t legacy_scores[sizeof legacy_ids];
    uint8_t needs_repair = 0u;
    uint32_t i;

    if (!journal_load(1u, 0u, SCORE_BACKUP_BLOB, &save_data, sizeof save_data, &needs_repair) &&
        save_data.version == SAVE_DATA_VER) {
        if (needs_repair) {
            scores_dirty = 1u;
            arcade_save_when_silent();
        }
        return;
    }

    save_data.version = SAVE_DATA_VER;
    for (i = 0u; i < MAX_GAMES_SLOTS; i++) save_data.hi[i] = 0u;

    if (!settings_load(legacy_scores, sizeof legacy_scores)) {
        for (i = 0u; i < sizeof legacy_ids; i++)
            save_data.hi[legacy_ids[i]] = legacy_scores[i];
        scores_dirty = 1u;
        arcade_save_when_silent();
    }
}

/* Called at a quiet point only. Failed writes retain RAM scores and get a
 * bounded retry budget. A later HOME/Game Over gives exhausted writes a new budget. */
static void arcade_flush_scores(void)
{
    if (!scores_flush_req) return;
    if (scores_save_attempts && (uint32_t)(fm1_ms - scores_last_attempt_ms) < SCORE_SAVE_RETRY_MS)
        return;

    scores_last_attempt_ms = fm1_ms;
    if (!journal_save(1u, 0u, SCORE_BACKUP_BLOB, &save_data, sizeof save_data)) {
        scores_dirty = 0u;
        scores_flush_req = 0u;
        scores_save_attempts = 0u;
    } else if (++scores_save_attempts >= SCORE_SAVE_MAX_ATTEMPTS) {
        scores_flush_req = 0u;
    }
}

static uint32_t arcade_rng = 0x12345678u;

static uint32_t arcade_rand(void)
{
    uint32_t x = arcade_rng ^ (fm1_ms & 0xFFu);
    if (x == 0u) x = 0xCAFEBABEu;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    arcade_rng = x;
    return x;
}

static void fmt_num(char *dst, uint16_t v, uint8_t digits)
{
    int32_t i;
    for (i = (int32_t)digits - 1; i >= 0; i--) {
        dst[i] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    dst[digits] = 0;
}

/* Alpha-blended text onto any solid RGB565 background (avoids black halo on colored tiles/tabs) */
static int32_t cv_text_bg(int32_t x, int32_t y, const felucca_font_t *f, const char *s,
                          uint16_t fg, uint16_t bg)
{
    uint16_t ramp[16];
    uint32_t fr = fg >> 11, fg_ = (fg >> 5) & 63u, fb = fg & 31u;
    uint32_t br = bg >> 11, bg_ = (bg >> 5) & 63u, bb = bg & 31u;
    uint32_t a;
    for (a = 0u; a < 16u; a++) {
        uint32_t ia = 15u - a;
        uint32_t r = (fr * a + br * ia + 7u) / 15u;
        uint32_t g = (fg_ * a + bg_ * ia + 7u) / 15u;
        uint32_t b = (fb * a + bb * ia + 7u) / 15u;
        ramp[a] = (uint16_t)((r << 11) | (g << 5) | b);
    }
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w, bpr;
        const uint8_t *gd;
        w = f->bw[gi];
        bpr = (w + 1u) / 2u;
        gd = f->data + f->off[gi];
        for (gy = 0u; gy < f->h; gy++) {
            for (gx = 0u; gx < w; gx++) {
                uint32_t v = gd[gy * bpr + gx / 2u];
                v = (gx & 1u) ? (v & 15u) : (v >> 4);
                if (v) cv_pset(x - f->pad + (int32_t)gx, y + (int32_t)gy, ramp[v]);
            }
        }
        x += f->adv[gi];
    }
    return x;
}

static void arcade_clear_glow(void)
{
#if BOARD_SMK37
    uint32_t nbtn = 18u;
#else
    uint32_t nbtn = 14u;
#endif
    uint32_t i;
    for (i = 0u; i < nbtn; i++) fm1_led_key_glow(i, 0);
    for (i = 0u; i < 27u; i++) fm1_led_key_glow(KEY_LED(i), 0);
}

/* Set active button LEDs (except BTN_PLAY, managed by game state) and key LEDs */
static void arcade_set_leds(uint32_t btn_mask, uint32_t key_mask)
{
#if BOARD_SMK37
    uint32_t nbtn = 18u;
#else
    uint32_t nbtn = 14u;
#endif
    uint32_t i;
    arcade_clear_glow();
    for (i = 0u; i < nbtn; i++) {
        if (i == BTN_PLAY) continue;
        fm1_led_key(i, (btn_mask & (1u << i)) ? 1 : 0);
    }
    for (i = 0u; i < 27u; i++) {
        fm1_led_key(KEY_LED(i), (key_mask & (1u << i)) ? 1 : 0);
    }
}

/* Unified model-aware control labels (FM-1 vs SMK-37 Pro/Elite/MKE-P37) */
#if BOARD_SMK37
#define UI_BTN_HOME_LBL   "PATCH"
#define UI_BTN_EDIT_LBL   "PARA"
#define UI_KNOB1_LBL      "K5"
#define UI_KNOB2_LBL      "K6"
#define UI_MENU_HINT      "PATCH: MENU"
#define UI_BACK_HINT      "PATCH: BACK TO MENU"
#define UI_RETRY_HINT     "PLAY: RETRY  PATCH: MENU"
#define UI_REMATCH_HINT   "PLAY: REMATCH PATCH: MENU"
#define UI_RESUME_HINT    "PLAY: RESUME  PATCH: MENU"
#define UI_CONTINUE_HINT  "PLAY: CONT.   PATCH: MENU"
#define UI_SIMON_VISUAL   "& SCREEN FLASHES!"
#else
#define UI_BTN_HOME_LBL   "HOME"
#define UI_BTN_EDIT_LBL   "EDIT"
#define UI_KNOB1_LBL      "KNOB1"
#define UI_KNOB2_LBL      "KNOB2"
#define UI_MENU_HINT      "HOME: MENU"
#define UI_BACK_HINT      "HOME: BACK TO MENU"
#define UI_RETRY_HINT     "PLAY: RETRY  HOME: MENU"
#define UI_REMATCH_HINT   "PLAY: REMATCH  HOME: MENU"
#define UI_RESUME_HINT    "PLAY: RESUME  HOME: MENU"
#define UI_CONTINUE_HINT  "PLAY: CONTINUE  HOME: MENU"
#define UI_SIMON_VISUAL   "& KEY LED FLASHES!"
#endif

static void arcade_draw_pause_banner(void)
{
    lcd_fill(14, 86, 212, 68, RGB(8, 12, 22));
    draw_text_box(20, 92, 200, &FONT_L, "PAUSE", RGB(255, 215, 70), 1);
    draw_text_box(16, 130, 208, &FONT_S, UI_RESUME_HINT, C_WHITE, 1);
}

static void arcade_draw_gameover_banner(const char *title, uint16_t title_col, uint16_t score, uint8_t new_hi)
{
    char buf[16] = "SCORE: 00000";
    lcd_fill(14, 70, 212, 102, RGB(8, 12, 22));
    draw_text_box(18, 76, 204, &FONT_L, title, title_col, 1);
    if (new_hi) {
        draw_text_box(18, 118, 204, &FONT_S, "NEW HIGH SCORE!", RGB(255, 215, 70), 1);
    } else {
        fmt_num(buf + 7, score, ARCADE_SCORE_DIGITS);
        draw_text_box(18, 118, 204, &FONT_S, buf, RGB(180, 230, 255), 1);
    }
    draw_text_box(16, 146, 208, &FONT_S, UI_RETRY_HINT, C_WHITE, 1);
}
