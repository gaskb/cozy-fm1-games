/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

/* 2048: Relaxed cozy tile-sliding puzzle for FM-1.
 * Slide with C/E/C#-D#/D or OCT-/OCT+/ENV/SEL.
 * Harmonious pentatonic audio feedback on merges; supports endless mode past 2048.
 */

enum {
    G2048_TITLE = 0,
    G2048_PLAY  = 1,
    G2048_WON   = 2,
    G2048_OVER  = 3
};

#define G2048_BX   18
#define G2048_BY   34
#define G2048_CELL 46
#define G2048_GAP  4

static const uint16_t G2048_BG_COL[16] = {
    RGB(62, 56, 50),   /* 0: empty */
    RGB(238, 228, 214),/* 1: 2 */
    RGB(236, 220, 192),/* 2: 4 */
    RGB(242, 174, 118),/* 3: 8 */
    RGB(245, 146, 94), /* 4: 16 */
    RGB(246, 120, 92), /* 5: 32 */
    RGB(242, 90, 58),  /* 6: 64 */
    RGB(236, 204, 110),/* 7: 128 */
    RGB(236, 198, 92), /* 8: 256 */
    RGB(236, 192, 72), /* 9: 512 */
    RGB(236, 184, 54), /* 10: 1024 */
    RGB(240, 178, 30), /* 11: 2048 */
    RGB(162, 92, 232), /* 12: 4096 */
    RGB(122, 82, 238), /* 13: 8192 */
    RGB(72, 152, 240), /* 14: 16384 */
    RGB(62, 200, 175)  /* 15: 32768 */
};

static const char *const G2048_LBL[16] = {
    "", "2", "4", "8", "16", "32", "64", "128",
    "256", "512", "1024", "2048", "4096", "8192", "16K", "32K"
};

static struct {
    uint8_t grid[4][4]; /* exponent: 0=empty, 1=2, 2=4 .. 15=32768 */
    uint8_t st, won_once;
    int8_t  spawn_r, spawn_c;
    uint16_t score;
} g2048;

static void g2048_spawn(void)
{
    uint8_t empty[16];
    uint32_t n = 0u, r, c;
    for (r = 0u; r < 4u; r++) {
        for (c = 0u; c < 4u; c++) {
            if (g2048.grid[r][c] == 0u) empty[n++] = (uint8_t)((r << 2) | c);
        }
    }
    if (n == 0u) {
        g2048.spawn_r = -1;
        g2048.spawn_c = -1;
        return;
    }
    {
        uint8_t pick = empty[arcade_rand() % n];
        uint8_t rr = pick >> 2;
        uint8_t cc = pick & 3u;
        g2048.grid[rr][cc] = ((arcade_rand() % 10u) == 0u) ? 2u : 1u; /* 90% 2, 10% 4 */
        g2048.spawn_r = (int8_t)rr;
        g2048.spawn_c = (int8_t)cc;
    }
}

static int g2048_has_moves(void)
{
    uint32_t r, c;
    for (r = 0u; r < 4u; r++) {
        for (c = 0u; c < 4u; c++) {
            uint8_t v = g2048.grid[r][c];
            if (v == 0u) return 1;
            if (v < 15u && c < 3u && g2048.grid[r][c + 1u] == v) return 1;
            if (v < 15u && r < 3u && g2048.grid[r + 1u][c] == v) return 1;
        }
    }
    return 0;
}

static void g2048_draw_board(void)
{
    uint32_t strip, r, c;
    uint16_t bg_outer = RGB(24, 21, 19);
    uint16_t bg_board = RGB(44, 39, 35);

    for (strip = 0u; strip < 2u; strip++) {
        int32_t sy = (int32_t)(strip * 120u);
        cv_begin(240, 120, bg_outer);

        if (strip == 0u) {
            char h1[14] = "S:00000";
            char h2[14] = "H:00000";
            fmt_num(h1 + 2, g2048.score, 5u);
            fmt_num(h2 + 2, save_data.hi[GID_2048], 5u);
            cv_rect(0, 0, 240, 28, RGB(32, 28, 25));
            cv_text_bg(8, 6, &FONT_S, "2048", RGB(245, 200, 65), RGB(32, 28, 25));
            cv_text_bg(62, 6, &FONT_S, h1, C_WHITE, RGB(32, 28, 25));
            cv_text_bg(154, 6, &FONT_S, h2, RGB(255, 215, 70), RGB(32, 28, 25));
        }

        /* Board frame */
        cv_rect(G2048_BX, G2048_BY - sy, 204, 204, bg_board);

        for (r = 0u; r < 4u; r++) {
            int32_t ty = G2048_BY + G2048_GAP + (int32_t)r * (G2048_CELL + G2048_GAP) - sy;
            if (ty + G2048_CELL <= 0 || ty >= 120) continue;
            for (c = 0u; c < 4u; c++) {
                int32_t tx = G2048_BX + G2048_GAP + (int32_t)c * (G2048_CELL + G2048_GAP);
                uint8_t exp = g2048.grid[r][c];
                uint16_t tc = G2048_BG_COL[exp < 16u ? exp : 15u];
                int is_new = ((int8_t)r == g2048.spawn_r && (int8_t)c == g2048.spawn_c);

                if (is_new && exp > 0u) {
                    cv_rect(tx - 1, ty - 1, G2048_CELL + 2, G2048_CELL + 2, RGB(255, 245, 160));
                }
                cv_rect(tx, ty, G2048_CELL, G2048_CELL, tc);

                if (exp > 0u) {
                    const char *lbl = G2048_LBL[exp < 16u ? exp : 15u];
                    uint16_t fg = (exp <= 2u) ? RGB(72, 62, 54) : C_WHITE;
                    int32_t lw = text_w(&FONT_L, lbl);
                    if (lw <= G2048_CELL - 4) {
                        cv_text_bg(tx + (G2048_CELL - lw) / 2, ty + 7, &FONT_L, lbl, fg, tc);
                    } else {
                        int32_t sw = text_w(&FONT_S, lbl);
                        cv_text_bg(tx + (G2048_CELL - sw) / 2, ty + 15, &FONT_S, lbl, fg, tc);
                    }
                }
            }
        }

        cv_blit(0, (uint32_t)sy);
    }
    lcd_sync();
}

static void g2048_start(void)
{
    uint32_t r, c;
    for (r = 0u; r < 4u; r++)
        for (c = 0u; c < 4u; c++)
            g2048.grid[r][c] = 0u;
    g2048.score = 0u;
    g2048.won_once = 0u;
    g2048.st = G2048_PLAY;
    g2048_spawn();
    g2048_spawn();
    fm1_led_key(BTN_PLAY, 1);
    sfx_start();
    g2048_draw_board();
}

/* Slide one 4-element line toward index 0; returns 1 if changed, updates score/max_exp */
static int g2048_slide_line(uint8_t line[4], uint8_t *max_exp, int *reached_2048)
{
    uint8_t tmp[4] = {0u, 0u, 0u, 0u};
    uint8_t out[4] = {0u, 0u, 0u, 0u};
    uint32_t i, w = 0u, o = 0u;
    int changed = 0;

    for (i = 0u; i < 4u; i++) {
        if (line[i] != 0u) tmp[w++] = line[i];
    }
    for (i = 0u; i < w; i++) {
        if (i + 1u < w && tmp[i] == tmp[i + 1u] && tmp[i] < 15u) {
            uint8_t ne = (uint8_t)(tmp[i] + 1u);
            uint32_t add = 1u << ne;
            uint32_t ns = (uint32_t)g2048.score + add;
            out[o++] = ne;
            g2048.score = (ns > 65535u) ? 65535u : (uint16_t)ns;
            if (ne > *max_exp) *max_exp = ne;
            if (ne == 11u) *reached_2048 = 1;
            i++;
        } else {
            out[o++] = tmp[i];
        }
    }
    for (i = 0u; i < 4u; i++) {
        if (line[i] != out[i]) changed = 1;
        line[i] = out[i];
    }
    return changed;
}

static void g2048_gameover(void)
{
    g2048.st = G2048_OVER;
    fm1_led_key(BTN_PLAY, 0);
    sfx_gameover();
    arcade_save_when_silent();
    lcd_fill(16, 84, 208, 82, C_BLACK);
    draw_text_box(20, 90, 200, &FONT_L, "GAME OVER", RGB(255, 90, 90), 1);
    draw_text_box(20, 134, 200, &FONT_S, "PLAY: RETRY  HOME: MENU", C_WHITE, 1);
}

/* dir: 0=left, 1=right, 2=up, 3=down */
static void g2048_move(uint8_t dir)
{
    uint32_t i, j;
    int moved = 0;
    uint8_t max_exp = 0u;
    int reached_2048 = 0;

    for (i = 0u; i < 4u; i++) {
        uint8_t line[4];
        for (j = 0u; j < 4u; j++) {
            if (dir == 0u)      line[j] = g2048.grid[i][j];
            else if (dir == 1u) line[j] = g2048.grid[i][3u - j];
            else if (dir == 2u) line[j] = g2048.grid[j][i];
            else                line[j] = g2048.grid[3u - j][i];
        }
        if (g2048_slide_line(line, &max_exp, &reached_2048)) {
            moved = 1;
            for (j = 0u; j < 4u; j++) {
                if (dir == 0u)      g2048.grid[i][j] = line[j];
                else if (dir == 1u) g2048.grid[i][3u - j] = line[j];
                else if (dir == 2u) g2048.grid[j][i] = line[j];
                else                g2048.grid[3u - j][i] = line[j];
            }
        }
    }

    if (!moved) {
        if (g2048_has_moves()) sfx_wall();
        else g2048_gameover();
        return;
    }

    arcade_record_hi(GID_2048, g2048.score);
    g2048_spawn();
    g2048_draw_board();

    if (reached_2048 && !g2048.won_once) {
        g2048.won_once = 1u;
        g2048.st = G2048_WON;
        sfx_check();
        arcade_save_when_silent();
        lcd_fill(16, 84, 208, 80, C_BLACK);
        draw_text_box(20, 90, 200, &FONT_L, "2048!", RGB(255, 215, 50), 1);
        draw_text_box(20, 134, 200, &FONT_S, "PLAY: CONTINUE  HOME: MENU", C_WHITE, 1);
        return;
    }

    if (max_exp > 0u) sfx_merge(max_exp);
    else sfx_turn();

    if (!g2048_has_moves()) g2048_gameover();
}

static void g2048_enter(void)
{
    bgm_set(0u);
    g2048.st = G2048_TITLE;
    fm1_led_key(BTN_PLAY, 0);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(16, 28, 208, &FONT_L, "2048", RGB(255, 200, 75), 1);
    draw_text_box(16, 78, 208, &FONT_S, "SLIDE & MERGE TILES", C_WHITE, 1);
    draw_text_box(16, 102, 208, &FONT_S, "C / E / C#-D# / D", RGB(120, 240, 160), 1);
    draw_text_box(16, 124, 208, &FONT_S, "OR OCT-/OCT+/ENV/SEL", RGB(160, 200, 255), 1);
    draw_text_box(16, 152, 208, &FONT_S, "HOME: BACK TO MENU", RGB(130, 140, 160), 1);
    draw_text_box(16, 194, 208, &FONT_S, "PRESS PLAY TO START", RGB(255, 215, 70), 1);
}

static int g2048_tick(const arcade_input_t *in)
{
    uint32_t down_btns = in->down_btns, down_keys = in->down_keys;

    if (down_btns & (1u << BTN_HOME)) {
        fm1_led_key(BTN_PLAY, 0);
        return 1;
    }

    if (g2048.st == G2048_TITLE || g2048.st == G2048_OVER) {
        if ((down_btns & ((1u << BTN_PLAY) | (1u << BTN_REC))) || (down_keys & MASK_KEY_F)) {
            g2048_start();
        }
        return 0;
    }

    if (g2048.st == G2048_WON) {
        if ((down_btns & (1u << BTN_PLAY)) || down_keys) {
            g2048.st = G2048_PLAY;
            g2048_draw_board();
        }
        return 0;
    }

    if ((down_keys & MASK_KEY_C) || (down_btns & (1u << BTN_OCT_DOWN)))      g2048_move(0u);
    else if ((down_keys & MASK_KEY_E) || (down_btns & (1u << BTN_OCT_UP)))   g2048_move(1u);
    else if ((down_keys & MASK_KEY_UP) || (down_btns & (1u << BTN_ENV)))     g2048_move(2u);
    else if ((down_keys & MASK_KEY_D) || (down_btns & (1u << BTN_SEL)))      g2048_move(3u);

    return 0;
}
