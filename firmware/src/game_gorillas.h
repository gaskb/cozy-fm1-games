/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

/* GORILLAS: Dual-knob artillery duel for FM-1
 * KNOB1 / C-E / OCT: Angle (5..85 deg)
 * KNOB2 / C#-D / ENV-SEL: Power (15..99)
 * PLAY / REC / F: Throw banana
 * 1P vs CPU (score/streak) & 2P DUEL modes, pixel-destructible skyline craters.
 */

enum {
    GOR_TITLE = 0,
    GOR_AIM   = 1,
    GOR_FLY   = 2,
    GOR_BOOM  = 3,
    GOR_WIN   = 4,
    GOR_OVER  = 5
};

#define GOR_NBLD     10u
#define GOR_BLD_W    24
#define GOR_SKY_TOP  40
#define GOR_TER_H    200u /* y = 40..239 */

/* Q8 cos/sin for 0..90 degrees (cos[d] = round(256*cos(d)), sin[d] = cos[90-d]) */
static const uint16_t GOR_COS_Q8[91] = {
    256,256,256,256,255,255,255,254,254,253,
    252,251,250,249,248,247,246,245,243,242,
    240,239,237,236,234,232,230,228,226,224,
    222,219,217,215,212,210,207,204,202,199,
    196,193,190,187,184,181,178,175,171,168,
    165,161,158,154,150,147,143,139,136,132,
    128,124,120,116,112,108,104,100, 96, 92,
     88, 83, 79, 75, 70, 66, 62, 57, 53, 49,
     44, 40, 36, 31, 27, 22, 18, 13,  9,  4, 0
};

/* 1-bit solid building mask for y=40..239, x=0..239 (6000 bytes in .pool) */
static uint8_t gor_solid[GOR_TER_H][30] POOL_STORAGE;

static const uint16_t GOR_BLD_PAL[4] = {
    RGB(165, 58, 62),  /* brick red */
    RGB(52, 128, 148), /* retro teal */
    RGB(92, 102, 132), /* slate blue */
    RGB(162, 118, 62)  /* sandstone */
};

static struct {
    uint8_t st, mode_2p, turn, round;
    uint8_t lives, shots_this_round;
    uint8_t p1_wins, p2_wins;
    uint16_t score;
    int8_t wind;           /* -6..+6 */
    uint8_t sun_shock;     /* >0 when banana passed near sun */

    uint8_t bld_top[GOR_NBLD]; /* screen Y of building roof (100..205) */
    uint8_t bld_col[GOR_NBLD];
    uint8_t win_seed;

    int16_t gx[2], gy[2];  /* gorilla center-bottom (feet on roof) */
    int16_t ang[2], pwr[2];

    /* Projectile in Q8 fixed-point */
    int32_t bx, by, vx, vy;
    uint8_t b_spin, fly_ticks, hit_who;
    int16_t boom_x, boom_y;
    uint8_t boom_r, boom_max;
    uint8_t cpu_wait;
    uint32_t last_ms, state_ms;
} gor;

static inline int gor_is_solid(int32_t x, int32_t y)
{
    if (x < 0 || x >= 240 || y < GOR_SKY_TOP) return 0;
    if (y >= 240) return 1;
    return (gor_solid[y - GOR_SKY_TOP][x >> 3] >> (x & 7)) & 1;
}

static inline void gor_set_solid(int32_t x, int32_t y, int val)
{
    uint32_t ry;
    if (x < 0 || x >= 240 || y < GOR_SKY_TOP || y >= 240) return;
    ry = (uint32_t)(y - GOR_SKY_TOP);
    if (val) gor_solid[ry][x >> 3] |= (uint8_t)(1u << (x & 7));
    else     gor_solid[ry][x >> 3] &= (uint8_t)~(1u << (x & 7));
}

static void gor_carve_crater(int32_t cx, int32_t cy, int32_t r)
{
    int32_t dx, dy, r2 = r * r;
    for (dy = -r; dy <= r; dy++) {
        for (dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r2) {
                gor_set_solid(cx + dx, cy + dy, 0);
            }
        }
    }
}

static void gor_gen_city(void)
{
    uint32_t b;
    int32_t x, y;
    uint8_t b1, b2;

    for (y = 0; y < (int32_t)GOR_TER_H; y++) {
        for (x = 0; x < 30; x++) gor_solid[y][x] = 0u;
    }

    for (b = 0u; b < GOR_NBLD; b++) {
        uint8_t h = (uint8_t)(48u + (arcade_rand() % 92u)); /* 48..139 px tall */
        if (b >= 3u && b <= 6u && h < 70u) h = (uint8_t)(h + 24u); /* taller skyline center */
        gor.bld_top[b] = (uint8_t)(240u - h);
        gor.bld_col[b] = (uint8_t)(arcade_rand() & 3u);
        for (y = gor.bld_top[b]; y < 240; y++) {
            for (x = (int32_t)(b * GOR_BLD_W); x < (int32_t)((b + 1u) * GOR_BLD_W) - 1; x++) {
                gor_set_solid(x, y, 1);
            }
        }
    }

    b1 = (uint8_t)(arcade_rand() & 1u);             /* building 0 or 1 */
    b2 = (uint8_t)(GOR_NBLD - 1u - (arcade_rand() & 1u)); /* building 8 or 9 */
    /* Keep gorilla roofs not too high so shots have room */
    if (gor.bld_top[b1] < 130u) {
        for (y = gor.bld_top[b1]; y < 130; y++)
            for (x = (int32_t)(b1 * GOR_BLD_W); x < (int32_t)((b1 + 1u) * GOR_BLD_W); x++)
                gor_set_solid(x, y, 0);
        gor.bld_top[b1] = 130u;
    }
    if (gor.bld_top[b2] < 130u) {
        for (y = gor.bld_top[b2]; y < 130; y++)
            for (x = (int32_t)(b2 * GOR_BLD_W); x < (int32_t)((b2 + 1u) * GOR_BLD_W); x++)
                gor_set_solid(x, y, 0);
        gor.bld_top[b2] = 130u;
    }

    gor.gx[0] = (int16_t)(b1 * GOR_BLD_W + 12u);
    gor.gy[0] = (int16_t)gor.bld_top[b1];
    gor.gx[1] = (int16_t)(b2 * GOR_BLD_W + 12u);
    gor.gy[1] = (int16_t)gor.bld_top[b2];

    gor.wind = (int8_t)((int32_t)(arcade_rand() % 11u) - 5); /* -5..+5 */
    gor.win_seed = (uint8_t)(arcade_rand() & 0xFFu);
    gor.sun_shock = 0u;
    gor.shots_this_round = 0u;
    gor.hit_who = 2u;
    gor.turn = 0u;
    gor.st = GOR_AIM;
}

static void gor_draw_gorilla(int32_t cx, int32_t foot_y, int32_t sy, uint8_t active, uint8_t dance)
{
    int32_t y = foot_y - sy;
    uint16_t fur = active ? RGB(230, 145, 55) : RGB(185, 115, 45);
    uint16_t face = RGB(255, 200, 130);
    int32_t arm_l = (dance && ((fm1_ms >> 7) & 1u)) ? -14 : -10;
    int32_t arm_r = (dance && !((fm1_ms >> 7) & 1u)) ? -14 : -10;

    if (y < -22 || y - 18 >= 120) return;

    /* Legs */
    cv_rect(cx - 5, y - 4, 4, 4, fur);
    cv_rect(cx + 1, y - 4, 4, 4, fur);
    /* Torso */
    cv_rect(cx - 6, y - 11, 12, 7, fur);
    /* Head */
    cv_rect(cx - 4, y - 16, 8, 5, fur);
    cv_rect(cx - 3, y - 15, 6, 3, face);
    /* Eyes */
    cv_pset(cx - 2, y - 14, C_BLACK);
    cv_pset(cx + 1, y - 14, C_BLACK);
    /* Arms */
    cv_rect(cx - 8, y + arm_l, 2, 6, fur);
    cv_rect(cx + 6, y + arm_r, 2, 6, fur);
    /* Active turn marker arrow above head */
    if (active && gor.st == GOR_AIM) {
        cv_rect(cx - 2, y - 22, 5, 2, RGB(255, 240, 80));
        cv_pset(cx, y - 20, RGB(255, 240, 80));
    }
}

static void gor_draw_scene(void)
{
    uint32_t strip;
    int32_t x, y;
    uint16_t hud_bg = RGB(12, 16, 30);

    for (strip = 0u; strip < 2u; strip++) {
        int32_t sy = (int32_t)(strip * 120u);
        uint16_t sky_c = (strip == 0u) ? RGB(20, 26, 62) : RGB(52, 38, 80);
        cv_begin(240, 120, sky_c);

        if (strip == 0u) {
            /* Sunset sky gradient bands */
            cv_rect(0, 72, 240, 24, RGB(34, 34, 78));
            cv_rect(0, 96, 240, 24, RGB(52, 38, 80));

            /* Top HUD (0..38) */
            cv_rect(0, 0, 240, 38, hud_bg);
            cv_rect(0, 38, 240, 1, RGB(55, 70, 110));

            {
                char top_l[16];
                char top_r[14];
                if (gor.mode_2p) {
                    top_l[0] = 'P'; top_l[1] = '1'; top_l[2] = ' ';
                    top_l[3] = (char)('0' + (gor.p1_wins % 10u));
                    top_l[4] = '-';
                    top_l[5] = (char)('0' + (gor.p2_wins % 10u));
                    top_l[6] = ' '; top_l[7] = 'P'; top_l[8] = '2'; top_l[9] = 0;
                } else {
                    top_l[0] = 'S'; top_l[1] = 'C'; top_l[2] = 'R'; top_l[3] = ' ';
                    fmt_num(top_l + 4, gor.score, ARCADE_SCORE_DIGITS);
                }
                cv_text_bg(6, 2, &FONT_S, top_l, RGB(255, 225, 90), hud_bg);

                if (gor.mode_2p) {
                    const char *t = (gor.turn == 0u) ? "P1 TURN" : "P2 TURN";
                    cv_text_bg(166, 2, &FONT_S, t, (gor.turn == 0u) ? RGB(110, 255, 140) : RGB(255, 130, 110), hud_bg);
                } else {
                    top_r[0] = 'L'; top_r[1] = (char)('0' + (gor.lives % 10u));
                    top_r[2] = ' '; top_r[3] = 'H'; top_r[4] = 'I'; top_r[5] = ' ';
                    fmt_num(top_r + 6, save_data.hi[GID_GORILLAS], ARCADE_SCORE_DIGITS);
                    cv_text_bg(234 - text_w(&FONT_S, top_r), 2, &FONT_S, top_r, RGB(160, 220, 255), hud_bg);
                }

                /* Second HUD row: Angle (K1) + Power (K2) + Wind */
                {
                    char ap[24] = "A:00  P:00";
                    uint8_t t = gor.turn;
                    fmt_num(ap + 2, (uint16_t)gor.ang[t], 2u);
                    ap[4] = ' '; ap[5] = ' '; ap[6] = 'P'; ap[7] = ':';
                    fmt_num(ap + 8, (uint16_t)gor.pwr[t], 2u);
                    cv_text_bg(6, 20, &FONT_S, ap, C_WHITE, hud_bg);
                }

                /* Wind indicator bar on right */
                {
                    int32_t wx = 175;
                    cv_text_bg(116, 20, &FONT_S, "WIND", RGB(145, 165, 195), hud_bg);
                    cv_rect(wx - 22, 26, 45, 4, RGB(32, 40, 62));
                    cv_rect(wx, 24, 1, 8, RGB(150, 170, 200));
                    if (gor.wind > 0) {
                        int32_t wl = gor.wind * 4;
                        cv_rect(wx + 1, 25, wl, 6, RGB(90, 230, 255));
                    } else if (gor.wind < 0) {
                        int32_t wl = (-gor.wind) * 4;
                        cv_rect(wx - wl, 25, wl, 6, RGB(255, 140, 90));
                    }
                }
            }

            /* Classic smiling/shocked Sun in center sky */
            {
                int32_t scx = 120, scy = 56;
                cv_rect(scx - 8, scy - 8, 16, 16, RGB(255, 220, 60));
                cv_rect(scx - 10, scy - 5, 20, 10, RGB(255, 220, 60));
                cv_rect(scx - 5, scy - 10, 10, 20, RGB(255, 220, 60));
                /* Eyes */
                cv_rect(scx - 4, scy - 3, 2, 2, C_BLACK);
                cv_rect(scx + 2, scy - 3, 2, 2, C_BLACK);
                /* Mouth */
                if (gor.sun_shock) {
                    cv_rect(scx - 2, scy + 2, 4, 4, C_BLACK);
                    cv_rect(scx - 1, scy + 3, 2, 2, RGB(255, 220, 60));
                } else {
                    cv_rect(scx - 3, scy + 3, 6, 1, C_BLACK);
                    cv_pset(scx - 4, scy + 2, C_BLACK);
                    cv_pset(scx + 3, scy + 2, C_BLACK);
                }
            }
        }

        /* Destructible buildings rendered directly from gor_solid mask */
        {
            int32_t y_start = (sy < GOR_SKY_TOP) ? GOR_SKY_TOP : sy;
            int32_t y_end = sy + 120;
            for (y = y_start; y < y_end; y++) {
                uint32_t ry = (uint32_t)(y - GOR_SKY_TOP);
                int32_t ly = y - sy;
                for (x = 0; x < 240; x++) {
                    if ((gor_solid[ry][x >> 3] >> (x & 7)) & 1u) {
                        uint32_t b = (uint32_t)x / GOR_BLD_W;
                        int32_t bx = x - (int32_t)(b * GOR_BLD_W);
                        int32_t by = y - (int32_t)gor.bld_top[b];
                        uint16_t col = GOR_BLD_PAL[gor.bld_col[b]];
                        /* Lit / dark apartment windows */
                        if (bx >= 4 && bx <= 19 && ((bx - 4) % 6) < 3 &&
                            by >= 6 && ((by - 6) % 9) < 5) {
                            uint32_t hsh = (b * 37u + (uint32_t)(bx / 6) * 17u +
                                            (uint32_t)(by / 9) * 29u + gor.win_seed);
                            col = (hsh & 3u) ? RGB(255, 225, 115) : RGB(24, 30, 48);
                        } else if (by == 0) {
                            col = RGB(205, 212, 225); /* roof trim */
                        }
                        cv_pset(x, ly, col);
                    }
                }
            }
        }

        /* Aim preview dotted arc for active human player (exact integer physics) */
        if (gor.st == GOR_AIM && (gor.mode_2p || gor.turn == 0u)) {
            uint8_t t = gor.turn;
            int32_t a = gor.ang[t];
            int32_t p = gor.pwr[t];
            int32_t ax = (gor.gx[t] + (t == 0u ? 6 : -6)) << 8;
            int32_t ay = (gor.gy[t] - 16) << 8;
            int32_t avx = ((int32_t)GOR_COS_Q8[a] * p) / 14;
            int32_t avy = -((int32_t)GOR_COS_Q8[90 - a] * p) / 14;
            int32_t k;
            if (t == 1u) avx = -avx;
            for (k = 1; k <= 12; k++) {
                ax += avx;
                ay += avy;
                avy += 20;
                if (((k - 1) & 3) == 0) avx += gor.wind * 3;
                if ((k & 1) == 0) {
                    int32_t px = ax >> 8;
                    int32_t py = (ay >> 8) - sy;
                    if (py >= 0 && py < 120) {
                        cv_rect(px - 1, py - 1, 2, 2, RGB(255, 250, 140));
                    }
                }
            }
        }

        /* Gorillas (skip killed gorilla after boom) */
        if (gor.hit_who != 0u) {
            gor_draw_gorilla(gor.gx[0], gor.gy[0], sy, gor.turn == 0u, (gor.st == GOR_WIN && gor.hit_who == 1u));
        }
        if (gor.hit_who != 1u) {
            gor_draw_gorilla(gor.gx[1], gor.gy[1], sy, gor.turn == 1u, (gor.st == GOR_WIN && gor.hit_who == 0u));
        }

        /* Flying spinning banana */
        if (gor.st == GOR_FLY) {
            int32_t px = gor.bx >> 8;
            int32_t py = (gor.by >> 8) - sy;
            if (py >= -6 && py < 126) {
                uint16_t bc = RGB(255, 235, 50);
                uint8_t sp = gor.b_spin & 3u;
                if (sp == 0u) {
                    cv_rect(px - 2, py - 1, 5, 2, bc);
                    cv_pset(px - 3, py, bc); cv_pset(px + 3, py, bc);
                } else if (sp == 1u) {
                    cv_rect(px - 1, py - 2, 2, 5, bc);
                    cv_pset(px + 1, py - 2, bc);
                } else if (sp == 2u) {
                    cv_rect(px - 2, py, 5, 2, bc);
                    cv_pset(px - 3, py - 1, bc); cv_pset(px + 3, py - 1, bc);
                } else {
                    cv_rect(px, py - 2, 2, 5, bc);
                    cv_pset(px - 1, py + 2, bc);
                }
            }
        }

        /* Explosion circle */
        if (gor.st == GOR_BOOM) {
            int32_t r = (int32_t)gor.boom_r;
            int32_t dy, dx, r2 = r * r;
            int32_t cy = gor.boom_y - sy;
            for (dy = -r; dy <= r; dy++) {
                int32_t py = cy + dy;
                if (py < 0 || py >= 120) continue;
                for (dx = -r; dx <= r; dx++) {
                    int32_t d2 = dx * dx + dy * dy;
                    if (d2 <= r2) {
                        uint16_t ec = (d2 * 3 < r2) ? RGB(255, 255, 200) :
                                      (d2 * 2 < r2) ? RGB(255, 175, 45) : RGB(235, 65, 35);
                        cv_pset(gor.boom_x + dx, py, ec);
                    }
                }
            }
        }

        cv_blit(0, (uint32_t)sy);
    }
    lcd_sync();
}

static void gor_launch_banana(uint8_t who)
{
    int32_t a = gor.ang[who];
    int32_t p = gor.pwr[who];
    gor.bx = (gor.gx[who] + (who == 0u ? 6 : -6)) << 8;
    gor.by = (gor.gy[who] - 16) << 8;
    gor.vx = ((int32_t)GOR_COS_Q8[a] * p) / 14;
    gor.vy = -((int32_t)GOR_COS_Q8[90 - a] * p) / 14;
    if (who == 1u) gor.vx = -gor.vx;
    gor.b_spin = 0u;
    gor.fly_ticks = 0u;
    gor.st = GOR_FLY;
    gor.last_ms = fm1_ms;
    if (who == 0u) gor.shots_this_round++;
    sfx_throw();
}

/* Integer ballistic search for CPU gorilla (player 1) */
static void gor_cpu_pick_shot(void)
{
    int32_t best_d = 999999;
    int32_t best_a = 45, best_p = 55;
    int32_t a, p;
    int32_t spread;

    for (a = 30; a <= 78; a += 6) {
        for (p = 32; p <= 94; p += 6) {
            int32_t bx = (gor.gx[1] - 6) << 8;
            int32_t by = (gor.gy[1] - 16) << 8;
            int32_t vx = -(((int32_t)GOR_COS_Q8[a] * p) / 14);
            int32_t vy = -(((int32_t)GOR_COS_Q8[90 - a] * p) / 14);
            int32_t step;
            for (step = 0; step < 260; step++) {
                int32_t px, py, dx, dy, d;
                bx += vx;
                by += vy;
                vy += 20;
                if ((step & 3) == 0) vx += gor.wind * 3;
                px = bx >> 8;
                py = by >> 8;
                if (px < -10 || px >= 250 || py >= 240) break;
                dx = px - gor.gx[0];
                dy = py - (gor.gy[0] - 8);
                d = dx * dx + dy * dy;
                if (d < best_d) {
                    best_d = d;
                    best_a = a;
                    best_p = p;
                }
                if (step > 4 && py >= GOR_SKY_TOP && gor_is_solid(px, py)) break;
            }
        }
    }

    /* Controlled imperfection: gentler on early rounds, sharper later */
    spread = (gor.round < 3u) ? (12 - (int32_t)gor.round * 3) : 4;
    if (spread < 3) spread = 3;
    best_a += (int32_t)(arcade_rand() % (uint32_t)(spread * 2 + 1)) - spread;
    best_p += (int32_t)(arcade_rand() % (uint32_t)(spread * 2 + 1)) - spread;
    if (best_a < 15) best_a = 15;
    if (best_a > 85) best_a = 85;
    if (best_p < 20) best_p = 20;
    if (best_p > 99) best_p = 99;
    gor.ang[1] = (int16_t)best_a;
    gor.pwr[1] = (int16_t)best_p;
}

static void gor_draw_title(void)
{
    const char *m = gor.mode_2p ? "MODE: 2P DUEL" : "MODE: 1P VS CPU";
    bgm_set(0u);
    fm1_led_key(BTN_PLAY, 0);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(12, 22, 216, &FONT_L, "GORILLAS", RGB(255, 195, 65), 1);
    draw_text_box(12, 64, 216, &FONT_S, m, RGB(110, 255, 140), 1);
    draw_text_box(12, 86, 216, &FONT_S, "(" UI_KNOB1_LBL " / C-E TO SWITCH)", RGB(130, 145, 170), 1);
    draw_text_box(12, 118, 216, &FONT_S, UI_KNOB1_LBL " / C-E: ANGLE", C_WHITE, 1);
    draw_text_box(12, 140, 216, &FONT_S, UI_KNOB2_LBL " / C#-D: POWER", C_WHITE, 1);
    draw_text_box(12, 162, 216, &FONT_S, "PLAY / REC / F: THROW", RGB(255, 225, 90), 1);
    draw_text_box(12, 180, 216, &FONT_S, UI_BACK_HINT, RGB(130, 140, 160), 1);
    draw_text_box(12, 202, 216, &FONT_S, "PRESS PLAY TO START", RGB(120, 230, 255), 1);
}

static void gor_start_match(void)
{
    gor.score = 0u;
    gor.round = 1u;
    gor.lives = 3u;
    gor.p1_wins = 0u;
    gor.p2_wins = 0u;
    gor.ang[0] = 45; gor.pwr[0] = 55;
    gor.ang[1] = 45; gor.pwr[1] = 55;
    gor_gen_city();
    fm1_led_key(BTN_PLAY, 1);
    sfx_start();
    gor_draw_scene();
}

static void gorillas_enter(void)
{
    gor.st = GOR_TITLE;
    gor.mode_2p = 0u;
    gor_draw_title();
}

static int gorillas_tick(const arcade_input_t *in)
{
    uint32_t down_btns = in->down_btns, down_keys = in->down_keys;

    if (down_btns & (1u << BTN_HOME)) {
        fm1_led_key(BTN_PLAY, 0);
        return 1;
    }

    if (gor.st == GOR_TITLE) {
        if (in->turn != 0 || (down_keys & (MASK_KEY_C | MASK_KEY_E)) ||
            (down_btns & ((1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP)))) {
            gor.mode_2p ^= 1u;
            sfx_turn();
            gor_draw_title();
        } else if ((down_btns & ((1u << BTN_PLAY) | (1u << BTN_REC))) || (down_keys & MASK_KEY_F)) {
            gor_start_match();
        }
        return 0;
    }

    if (gor.st == GOR_OVER) {
        if ((down_btns & ((1u << BTN_PLAY) | (1u << BTN_REC))) || (down_keys & MASK_KEY_F)) {
            gor_start_match();
        }
        return 0;
    }

    if (gor.st == GOR_WIN) {
        if ((uint32_t)(fm1_ms - gor.state_ms) >= 1600u) {
            if (gor.mode_2p) {
                if (gor.p1_wins >= 3u || gor.p2_wins >= 3u) {
                    gor.st = GOR_OVER;
                    fm1_led_key(BTN_PLAY, 0);
                    lcd_fill(16, 78, 208, 86, C_BLACK);
                    draw_text_box(20, 86, 200, &FONT_L, gor.p1_wins >= 3u ? "P1 WINS!" : "P2 WINS!", RGB(255, 220, 70), 1);
                    draw_text_box(16, 132, 208, &FONT_S, UI_REMATCH_HINT, C_WHITE, 1);
                    return 0;
                }
            } else if (gor.lives == 0u) {
                gor.st = GOR_OVER;
                fm1_led_key(BTN_PLAY, 0);
                sfx_gameover();
                arcade_save_when_silent();
                lcd_fill(16, 76, 208, 90, C_BLACK);
                arcade_draw_gameover_banner("GAME OVER", RGB(255, 90, 90), gor.score, gor.score >= save_data.hi[GID_GORILLAS] && gor.score > 0u);
                return 0;
            }
            gor.round++;
            gor_gen_city();
            gor_draw_scene();
        } else if ((uint32_t)(fm1_ms - gor.last_ms) >= 160u) {
            gor.last_ms = fm1_ms;
            gor_draw_scene();
        }
        return 0;
    }

    if (gor.st == GOR_AIM) {
        /* CPU turn in 1P mode */
        if (!gor.mode_2p && gor.turn == 1u) {
            if ((uint32_t)(fm1_ms - gor.state_ms) >= 650u) {
                gor_cpu_pick_shot();
                gor_draw_scene();
                gor_launch_banana(1u);
            }
            return 0;
        }

        /* Human aim controls: KNOB1/C-E/OCT -> visual clockwise/CCW aim, KNOB2/C#-D/ENV-SEL -> Power */
        {
            uint8_t t = gor.turn;
            int32_t dir_cw = in->turn * 2;
            int32_t dp = in->enc_knob[1] * 2;
            int changed = 0;

            if ((down_keys & MASK_KEY_C) || (down_btns & (1u << BTN_OCT_DOWN))) dir_cw -= 2;
            if ((down_keys & MASK_KEY_E) || (down_btns & (1u << BTN_OCT_UP)))   dir_cw += 2;
            if ((down_keys & MASK_KEY_UP) || (down_btns & (1u << BTN_ENV)))     dp += 3;
            if ((down_keys & MASK_KEY_D)  || (down_btns & (1u << BTN_SEL)))     dp -= 3;

            if (dir_cw != 0) {
                int32_t da = (t == 0u) ? -dir_cw : dir_cw;
                gor.ang[t] = (int16_t)(gor.ang[t] + da);
                if (gor.ang[t] < 5)  gor.ang[t] = 5;
                if (gor.ang[t] > 85) gor.ang[t] = 85;
                changed = 1;
            }
            if (dp != 0) {
                gor.pwr[t] = (int16_t)(gor.pwr[t] + dp);
                if (gor.pwr[t] < 15) gor.pwr[t] = 15;
                if (gor.pwr[t] > 99) gor.pwr[t] = 99;
                changed = 1;
            }
            if (changed) gor_draw_scene();

            if ((down_btns & ((1u << BTN_PLAY) | (1u << BTN_REC))) || (down_keys & MASK_KEY_F)) {
                gor_launch_banana(t);
            }
        }
        return 0;
    }

    if (gor.st == GOR_FLY) {
        if ((uint32_t)(fm1_ms - gor.last_ms) >= 24u) {
            int32_t px, py;
            uint8_t g;
            gor.last_ms = fm1_ms;
            gor.bx += gor.vx;
            gor.by += gor.vy;
            gor.vy += 20; /* gravity */
            if ((gor.fly_ticks & 3u) == 0u) gor.vx += gor.wind * 3;
            gor.fly_ticks++;
            gor.b_spin++;

            px = gor.bx >> 8;
            py = gor.by >> 8;

            /* Sun shock easter egg */
            if (px >= 106 && px <= 134 && py >= 42 && py <= 70) {
                gor.sun_shock = 1u;
            }

            /* Out of bounds horizontally or way below screen */
            if (px < -12 || px >= 252 || py >= 244) {
                gor.turn ^= 1u;
                gor.st = GOR_AIM;
                gor.state_ms = fm1_ms;
                gor_draw_scene();
                return 0;
            }

            /* Check gorilla hits (allow 4 ticks grace for thrower) */
            for (g = 0u; g < 2u; g++) {
                if (gor.fly_ticks < 6u && g == gor.turn) continue;
                if (px >= gor.gx[g] - 9 && px <= gor.gx[g] + 9 &&
                    py >= gor.gy[g] - 18 && py <= gor.gy[g] + 2) {
                    gor.hit_who = g;
                    gor.boom_x = (int16_t)gor.gx[g];
                    gor.boom_y = (int16_t)(gor.gy[g] - 8);
                    gor.boom_r = 4u;
                    gor.boom_max = 22u;
                    gor.st = GOR_BOOM;
                    gor_carve_crater(gor.boom_x, gor.boom_y, 16);
                    sfx_boom();
                    gor_draw_scene();
                    return 0;
                }
            }

            /* Check solid building collision */
            if (gor.fly_ticks > 3u && py >= GOR_SKY_TOP && gor_is_solid(px, py)) {
                gor.hit_who = 2u;
                gor.boom_x = (int16_t)px;
                gor.boom_y = (int16_t)py;
                gor.boom_r = 3u;
                gor.boom_max = 13u;
                gor.st = GOR_BOOM;
                gor_carve_crater(px, py, 11);
                sfx_boom();
                gor_draw_scene();
                return 0;
            }

            gor_draw_scene();
        }
        return 0;
    }

    if (gor.st == GOR_BOOM) {
        if ((uint32_t)(fm1_ms - gor.last_ms) >= 36u) {
            gor.last_ms = fm1_ms;
            gor.boom_r = (uint8_t)(gor.boom_r + 3u);
            if (gor.boom_r > gor.boom_max) {
                if (gor.hit_who < 2u) {
                    /* Someone got hit! */
                    gor.st = GOR_WIN;
                    gor.state_ms = fm1_ms;
                    if (gor.mode_2p) {
                        if (gor.hit_who == 1u) gor.p1_wins++;
                        else gor.p2_wins++;
                        sfx_check();
                    } else {
                        if (gor.hit_who == 1u) {
                            uint16_t bonus = (gor.shots_this_round <= 1u) ? 50u :
                                             (gor.shots_this_round == 2u) ? 25u : 0u;
                            gor.score = arcade_score_add(gor.score, 100u + bonus);
                            arcade_record_hi(GID_GORILLAS, gor.score);
                            sfx_check();
                        } else {
                            if (gor.lives > 0u) gor.lives--;
                            sfx_crash();
                        }
                    }
                    gor_draw_scene();
                    if (gor.hit_who == 1u) {
                        draw_text_box(36, 76, 168, &FONT_S, "DIRECT HIT!", RGB(110, 255, 140), 1);
                    } else {
                        draw_text_box(36, 76, 168, &FONT_S, gor.mode_2p ? "P2 SCORES!" : "YOU GOT HIT!", RGB(255, 110, 95), 1);
                    }
                } else {
                    gor.turn ^= 1u;
                    gor.st = GOR_AIM;
                    gor.state_ms = fm1_ms;
                    gor_draw_scene();
                }
            } else {
                gor_draw_scene();
            }
        }
    }
    return 0;
}
