/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>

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

static void arcade_record_hi(uint8_t gid, uint16_t score)
{
    if (gid < MAX_GAMES_SLOTS && score > save_data.hi[gid]) {
        save_data.hi[gid] = score;
        scores_dirty = 1u;
    }
}

/* Request a deferred flash save as soon as audio goes silent (e.g. on Game Over) */
static void arcade_save_when_silent(void)
{
    if (scores_dirty) scores_flush_req = 1u;
}

/* Immediate flash save (call only when audio is stopped, e.g. on HOME / menu) */
static void arcade_flush_scores(void)
{
    if (!scores_dirty) {
        scores_flush_req = 0u;
        return;
    }
    scores_dirty = 0u;
    scores_flush_req = 0u;
    settings_save(&save_data, sizeof save_data);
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
