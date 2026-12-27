/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

enum { DD_TITLE = 0, DD_PLAY = 1, DD_PAUSE = 2, DD_OVER = 3 };

#define DD_W     15u
#define DD_H     13u
#define DD_CELL  16
#define DD_BY    28
#define DD_NENEM 4u
#define DD_NROCK 3u

static const int8_t DD_EX[DD_NENEM] = {2, 12, 3, 11};
static const int8_t DD_EY[DD_NENEM] = {4, 4, 10, 9};

static struct {
    uint8_t dirt[DD_H][DD_W]; /* 1 = dirt, 0 = tunnel */
    int8_t px, py;
    uint8_t dir, lives, stage, st, anim;
    uint8_t invuln;
    uint8_t pump_t;           /* >0 while harpoon line is drawn */
    uint8_t pump_len;         /* 1 or 2 tiles */
    uint8_t pump_cd;          /* auto-pump cooldown when holding F/REC */
    uint16_t score;
    uint32_t last_ms, en_ms;
    struct {
        int8_t x, y;
        uint8_t dir, alive, kind, inflate, deflate_cd, ghost, ghost_cd, ghost_step;
    } en[DD_NENEM];
    struct {
        int8_t x, y;
        uint8_t active, falling, wobble, kills;
    } rock[DD_NROCK];
} dd;

static uint16_t dd_layer_col(uint32_t r)
{
    if (r == 0u) return RGB(50, 160, 235);
    if (r <= 3u) return RGB(225, 155, 55);
    if (r <= 6u) return RGB(195, 105, 35);
    if (r <= 9u) return RGB(150, 65, 25);
    return RGB(115, 35, 25);
}

static void dd_reset_positions(void)
{
    uint32_t i;
    dd.px = 7; dd.py = 6; dd.dir = 0u;
    dd.pump_t = 0u; dd.pump_len = 0u; dd.pump_cd = 0u;
    dd.invuln = 12u;
    for (i = 0u; i < DD_NENEM; i++) {
        if (!dd.en[i].alive) continue;
        dd.en[i].x = DD_EX[i];
        dd.en[i].y = DD_EY[i];
        dd.en[i].dir = (i & 1u) ? 2u : 0u;
        dd.en[i].inflate = 0u;
        dd.en[i].deflate_cd = 0u;
        dd.en[i].ghost = 0u;
        dd.en[i].ghost_cd = (uint8_t)(22u + i * 10u);
        dd.en[i].ghost_step = 0u;
    }
}

static void dd_init_stage(void)
{
    uint32_t r, c, i;
    uint32_t n_en = (dd.stage == 1u) ? 3u : 4u;
    for (r = 0u; r < DD_H; r++) {
        for (c = 0u; c < DD_W; c++) {
            dd.dirt[r][c] = (r == 0u) ? 0u : 1u;
        }
    }
    /* Central vertical shaft & start room */
    for (r = 0u; r <= 6u; r++) dd.dirt[r][7] = 0u;
    dd.dirt[6][6] = 0u; dd.dirt[6][8] = 0u;

    /* Enemy caves (3 enemies on stage 1, 4 on stage 2+) */
    for (i = 0u; i < DD_NENEM; i++) {
        dd.en[i].alive = (i < n_en) ? 1u : 0u;
        dd.en[i].kind = (uint8_t)(i & 1u);
        if (dd.en[i].alive) {
            dd.dirt[DD_EY[i]][DD_EX[i]] = 0u;
            if (DD_EX[i] > 1) dd.dirt[DD_EY[i]][DD_EX[i] - 1] = 0u;
            if (DD_EX[i] < 13) dd.dirt[DD_EY[i]][DD_EX[i] + 1] = 0u;
        }
    }

    /* 3 Rocks with solid dirt beneath them */
    static const int8_t RX[DD_NROCK] = {2, 12, 7};
    static const int8_t RY[DD_NROCK] = {2, 2, 8};
    for (i = 0u; i < DD_NROCK; i++) {
        dd.rock[i].x = RX[i]; dd.rock[i].y = RY[i];
        dd.rock[i].active = 1u; dd.rock[i].falling = 0u;
        dd.rock[i].wobble = 0u; dd.rock[i].kills = 0u;
        dd.dirt[RY[i] + 1][RX[i]] = 1u;
    }

    dd_reset_positions();
}

static void dd_draw(void)
{
    static const int8_t DX[4] = {1, 0, -1, 0};
    static const int8_t DY[4] = {0, 1, 0, -1};
    uint32_t strip, r, c, i;
    char h1[12] = "SCR 0000", h2[12] = "L3  HI 0000";
    fmt_num(h1 + 4, dd.score, 4u);
    h2[1] = (char)('0' + (dd.lives % 10u));
    fmt_num(h2 + 7, save_data.hi[GID_DIGDUG] > 9999u ? 9999u : save_data.hi[GID_DIGDUG], 4u);

    for (strip = 0u; strip < 2u; strip++) {
        int32_t y_off = (int32_t)(strip * 120u);
        cv_begin(240, 120, C_BLACK);

        if (strip == 0u) {
            cv_text(6, 4, &FONT_S, h1, RGB(120, 220, 255));
            cv_text(132, 4, &FONT_S, h2, RGB(255, 215, 70));
        }

        for (r = 0u; r < DD_H; r++) {
            int32_t py = DD_BY + (int32_t)r * DD_CELL - y_off;
            if (py + DD_CELL <= 0 || py >= 120) continue;
            for (c = 0u; c < DD_W; c++) {
                int32_t px = (int32_t)c * DD_CELL;
                if (dd.dirt[r][c] || r == 0u) {
                    cv_rect(px, py, DD_CELL, DD_CELL, dd_layer_col(r));
                    if (r == 1u) cv_rect(px, py, DD_CELL, 3, RGB(50, 195, 65));
                } else {
                    cv_rect(px, py, DD_CELL, DD_CELL, RGB(16, 12, 16));
                }
            }
        }

        /* Rocks */
        for (i = 0u; i < DD_NROCK; i++) {
            int32_t rx, ry;
            if (!dd.rock[i].active) continue;
            rx = (int32_t)dd.rock[i].x * DD_CELL + (dd.rock[i].wobble ? ((dd.anim & 1u) ? 2 : -2) : 0);
            ry = DD_BY + (int32_t)dd.rock[i].y * DD_CELL - y_off;
            if (ry + DD_CELL > 0 && ry < 120) {
                cv_rect(rx + 2, ry + 2, 12, 12, RGB(145, 145, 165));
                cv_rect(rx + 4, ry + 3, 5, 4, RGB(195, 195, 215));
                cv_rect(rx + 4, ry + 11, 8, 2, RGB(95, 95, 115));
            }
        }

        /* Enemies (Pooka red / Fygar green; ghost = blinking white eyes; inflated = big balloon!) */
        for (i = 0u; i < DD_NENEM; i++) {
            int32_t ex, ey, pad;
            uint16_t col;
            if (!dd.en[i].alive) continue;
            ex = (int32_t)dd.en[i].x * DD_CELL;
            ey = DD_BY + (int32_t)dd.en[i].y * DD_CELL - y_off;
            if (ey + DD_CELL <= 0 || ey >= 120) continue;

            if (dd.en[i].ghost) {
                /* Clearly visible ghost eyes phasing through dirt */
                if ((dd.anim & 1u) == 0u) {
                    cv_rect(ex + 3, ey + 5, 4, 5, C_WHITE);
                    cv_rect(ex + 9, ey + 5, 4, 5, C_WHITE);
                    cv_rect(ex + 4, ey + 7, 2, 2, C_BLACK);
                    cv_rect(ex + 10, ey + 7, 2, 2, C_BLACK);
                }
            } else {
                pad = (dd.en[i].inflate >= 2u) ? 0 : (dd.en[i].inflate == 1u) ? 1 : 3;
                col = dd.en[i].kind ? RGB(55, 215, 85) : RGB(240, 55, 55);
                if (dd.en[i].inflate >= 2u && (dd.anim & 1u)) col = RGB(255, 220, 90);
                cv_rect(ex + pad, ey + pad, DD_CELL - pad * 2, DD_CELL - pad * 2, col);
                cv_rect(ex + 4, ey + 4, 3, 3, RGB(255, 235, 80));
                cv_rect(ex + 9, ey + 4, 3, 3, RGB(255, 235, 80));
            }
        }

        /* Dig Dug hero + visible connected harpoon hose */
        {
            int32_t mx = (int32_t)dd.px * DD_CELL;
            int32_t my = DD_BY + (int32_t)dd.py * DD_CELL - y_off;

            if (dd.pump_t > 0u && dd.pump_len > 0u) {
                int32_t step;
                for (step = 1; step <= (int32_t)dd.pump_len; step++) {
                    int32_t hx = mx + DX[dd.dir] * step * DD_CELL;
                    int32_t hy = my + DY[dd.dir] * step * DD_CELL;
                    if (hy + DD_CELL <= 0 || hy >= 120) continue;
                    if (DX[dd.dir] != 0) {
                        cv_rect(hx, hy + 6, DD_CELL, 4, RGB(255, 240, 90));
                        cv_rect(hx + (DX[dd.dir] > 0 ? 11 : 1), hy + 4, 4, 8, C_WHITE);
                    } else {
                        cv_rect(hx + 6, hy, 4, DD_CELL, RGB(255, 240, 90));
                        cv_rect(hx + 4, hy + (DY[dd.dir] > 0 ? 11 : 1), 8, 4, C_WHITE);
                    }
                }
            }

            if ((dd.invuln == 0u || (dd.anim & 1u) == 0u) && my + DD_CELL > 0 && my < 120) {
                cv_rect(mx + 3, my + 2, 10, 12, C_WHITE);
                cv_rect(mx + 3, my + 7, 10, 4, RGB(60, 130, 255));
                /* Visor faces current direction */
                if (dd.dir == 0u)      cv_rect(mx + 8, my + 3, 5, 3, RGB(255, 210, 175));
                else if (dd.dir == 2u) cv_rect(mx + 3, my + 3, 5, 3, RGB(255, 210, 175));
                else                   cv_rect(mx + 5, my + 3, 6, 3, RGB(255, 210, 175));
            }
        }
        cv_blit(0, y_off);
    }
}

static void dd_die(void)
{
    sfx_crash();
    if (dd.lives > 1u) {
        dd.lives--;
        dd_reset_positions();
    } else {
        dd.lives = 0u;
        dd.st = DD_OVER;
        fm1_led_key(BTN_PLAY, 0);
        sfx_gameover();
    arcade_save_when_silent();
        dd_draw();
        lcd_fill(20, 84, 200, 82, C_BLACK);
        draw_text_box(24, 90, 192, &FONT_L, "GAME OVER", RGB(255, 90, 90), 1);
        draw_text_box(24, 134, 192, &FONT_S, "PLAY: RETRY  HOME: MENU", C_WHITE, 1);
    }
}

static void dd_fire_pump(void)
{
    static const int8_t DX[4] = {1, 0, -1, 0};
    static const int8_t DY[4] = {0, 1, 0, -1};
    uint32_t i, step;
    uint8_t hit = 0u;

    dd.pump_t = 3u;
    dd.pump_len = 1u;
    dd.pump_cd = 2u;
    sfx_blip(84u, 20u);

    /* Reach up to 2 tiles along facing direction (can pierce 1 tile of dirt) */
    for (step = 1u; step <= 2u; step++) {
        int8_t tx = (int8_t)(dd.px + DX[dd.dir] * (int8_t)step);
        int8_t ty = (int8_t)(dd.py + DY[dd.dir] * (int8_t)step);
        if (tx < 0 || tx >= (int8_t)DD_W || ty < 1 || ty >= (int8_t)DD_H) break;
        dd.pump_len = (uint8_t)step;

        for (i = 0u; i < DD_NENEM; i++) {
            if (!dd.en[i].alive) continue;
            if (dd.en[i].x == tx && dd.en[i].y == ty) {
                dd.en[i].ghost = 0u;
                dd.en[i].inflate++;
                dd.en[i].deflate_cd = 12u; /* stunned for ~1.6s */
                hit = 1u;
                if (dd.en[i].inflate >= 3u) {
                    dd.en[i].alive = 0u;
                    dd.score += 200u;
                    if (dd.score > save_data.hi[GID_DIGDUG]) { save_data.hi[GID_DIGDUG] = dd.score; scores_dirty = 1u; }
                    sfx_eat();
                } else {
                    sfx_blip(92u, 22u);
                }
                break;
            }
        }
        if (hit) break;
        if (dd.dirt[ty][tx]) break; /* stops after 1 tile into solid dirt */
    }
}

static void dd_start(void)
{
    dd.score = 0u; dd.lives = 3u; dd.stage = 1u; dd.anim = 0u;
    dd.st = DD_PLAY; dd.last_ms = fm1_ms; dd.en_ms = fm1_ms;
    dd_init_stage();
    fm1_led_key(BTN_PLAY, 1);
    sfx_start();
    dd_draw();
}

static void digdug_enter(void)
{
    bgm_set(0u);
    dd.st = DD_TITLE;
    fm1_led_key(BTN_PLAY, 0);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(16, 34, 208, &FONT_L, "DIG DUG", RGB(255, 165, 55), 1);
    draw_text_box(16, 80, 208, &FONT_S, "C / C#-D# / D / E: DIG", C_WHITE, 1);
    draw_text_box(16, 102, 208, &FONT_S, "HOLD OR TAP F/REC: PUMP!", RGB(255, 235, 90), 1);
    draw_text_box(16, 124, 208, &FONT_S, "PUMP 3X TO POP MONSTERS", RGB(120, 235, 140), 1);
    draw_text_box(16, 146, 208, &FONT_S, "DIG UNDER ROCKS TO CRUSH", RGB(160, 190, 230), 1);
    draw_text_box(16, 190, 208, &FONT_S, "PRESS PLAY TO START", RGB(120, 255, 140), 1);
}

static int digdug_tick(const arcade_input_t *in)
{
    uint32_t down_btns = in->down_btns, down_keys = in->down_keys;
    uint32_t keys_held = in->held_keys, btns_held = in->held_btns;
    int32_t enc_turn = in->turn;
    static const int8_t DX[4] = {1, 0, -1, 0};
    static const int8_t DY[4] = {0, 1, 0, -1};
    uint8_t redraw = 0u;
    (void)enc_turn;

    if (down_btns & (1u << BTN_HOME)) { fm1_led_key(BTN_PLAY, 0); return 1; }
    if (dd.st == DD_TITLE || dd.st == DD_OVER) {
        if ((down_btns & (1u << BTN_PLAY)) || down_keys) dd_start();
        return 0;
    }
    if (down_btns & (1u << BTN_PLAY)) {
        if (dd.st == DD_PLAY) {
            dd.st = DD_PAUSE;
            fm1_led_key(BTN_PLAY, 0);
            draw_text_box(50, 104, 140, &FONT_L, "PAUSE", RGB(255, 215, 70), 1);
        } else {
            dd.st = DD_PLAY;
            fm1_led_key(BTN_PLAY, 1);
            dd.last_ms = fm1_ms;
            dd.en_ms = fm1_ms;
        }
    }
    if (dd.st != DD_PLAY) return 0;

    /* Immediate pump on tap F or REC */
    if ((down_keys & MASK_KEY_F) || (down_btns & (1u << BTN_REC))) {
        dd_fire_pump();
        redraw = 1u;
    }

    /* Player & rock step (130ms) */
    if ((uint32_t)(fm1_ms - dd.last_ms) >= 130u) {
        uint32_t i, alive_cnt = 0u;
        int8_t mv = -1;
        uint8_t holding_pump = ((keys_held & MASK_KEY_F) || (btns_held & (1u << BTN_REC))) ? 1u : 0u;
        dd.last_ms = fm1_ms;
        dd.anim++;
        redraw = 1u;

        if (dd.invuln > 0u) dd.invuln--;
        if (dd.pump_t > 0u) dd.pump_t--;
        if (dd.pump_cd > 0u) dd.pump_cd--;

        /* Hold-to-pump auto-fire makes inflating super comfortable! */
        if (holding_pump && dd.pump_cd == 0u) {
            dd_fire_pump();
        }

        /* Deflate countdown on stunned enemies */
        for (i = 0u; i < DD_NENEM; i++) {
            if (!dd.en[i].alive) continue;
            alive_cnt++;
            if (dd.en[i].inflate > 0u) {
                if (dd.en[i].deflate_cd > 0u) dd.en[i].deflate_cd--;
                else {
                    dd.en[i].inflate--;
                    dd.en[i].deflate_cd = 8u;
                }
            }
        }

        if (alive_cnt == 0u) {
            dd.stage++;
            dd.score += 300u;
            if (dd.score > save_data.hi[GID_DIGDUG]) { save_data.hi[GID_DIGDUG] = dd.score; scores_dirty = 1u; }
            dd_init_stage();
            sfx_line();
            dd_draw();
            return 0;
        }

        /* Move / dig (only if not actively holding pump) */
        if (!holding_pump) {
            if ((keys_held & MASK_KEY_E) || (btns_held & (1u << BTN_OCT_UP)))        mv = 0;
            else if ((keys_held & MASK_KEY_D) || (btns_held & (1u << BTN_SEL)))      mv = 1;
            else if ((keys_held & MASK_KEY_C) || (btns_held & (1u << BTN_OCT_DOWN))) mv = 2;
            else if ((keys_held & MASK_KEY_UP) || (btns_held & (1u << BTN_ENV)))     mv = 3;
        }

        if (mv >= 0) {
            int8_t nx = (int8_t)(dd.px + DX[mv]), ny = (int8_t)(dd.py + DY[mv]);
            uint8_t blocked = 0u;
            dd.dir = (uint8_t)mv;
            if (nx >= 0 && nx < (int8_t)DD_W && ny >= 1 && ny < (int8_t)DD_H) {
                for (i = 0u; i < DD_NROCK; i++) {
                    if (dd.rock[i].active && dd.rock[i].x == nx && dd.rock[i].y == ny) blocked = 1u;
                }
                if (!blocked) {
                    dd.px = nx; dd.py = ny;
                    if (dd.dirt[ny][nx]) {
                        dd.dirt[ny][nx] = 0u;
                        dd.score += 1u;
                        if (dd.score > save_data.hi[GID_DIGDUG]) { save_data.hi[GID_DIGDUG] = dd.score; scores_dirty = 1u; }
                        sfx_blip(56u, 8u);
                    }
                }
            }
        }

        /* Fair rock wobble (~0.9s warning) & fall */
        for (i = 0u; i < DD_NROCK; i++) {
            uint32_t e;
            if (!dd.rock[i].active) continue;
            if (!dd.rock[i].falling) {
                if (dd.rock[i].y + 1 < (int8_t)DD_H && dd.dirt[dd.rock[i].y + 1][dd.rock[i].x] == 0u) {
                    if (dd.rock[i].wobble < 7u) {
                        dd.rock[i].wobble++;
                        /* Extra grace if player is still directly underneath */
                        if (dd.rock[i].wobble == 5u && dd.px == dd.rock[i].x && dd.py == dd.rock[i].y + 1) {
                            dd.rock[i].wobble = 4u;
                        }
                    } else {
                        dd.rock[i].falling = 1u;
                        dd.rock[i].wobble = 0u;
                    }
                }
            } else {
                int8_t ny = (int8_t)(dd.rock[i].y + 1);
                if (ny >= (int8_t)DD_H || dd.dirt[ny][dd.rock[i].x]) {
                    dd.rock[i].active = 0u;
                    sfx_wall();
                } else {
                    dd.rock[i].y = ny;
                    if (dd.invuln == 0u && dd.px == dd.rock[i].x && dd.py == dd.rock[i].y) {
                        dd_die();
                        return 0;
                    }
                    for (e = 0u; e < DD_NENEM; e++) {
                        if (dd.en[e].alive && dd.en[e].x == dd.rock[i].x && dd.en[e].y == dd.rock[i].y) {
                            dd.en[e].alive = 0u;
                            dd.rock[i].kills++;
                            dd.score = (uint16_t)(dd.score + (dd.rock[i].kills > 1u ? 800u : 400u));
                            if (dd.score > save_data.hi[GID_DIGDUG]) { save_data.hi[GID_DIGDUG] = dd.score; scores_dirty = 1u; }
                            sfx_eat();
                        }
                    }
                }
            }
        }

        /* Check contact with non-inflated enemies */
        if (dd.invuln == 0u) {
            for (i = 0u; i < DD_NENEM; i++) {
                if (dd.en[i].alive && dd.en[i].inflate == 0u && dd.en[i].x == dd.px && dd.en[i].y == dd.py) {
                    dd_die();
                    return 0;
                }
            }
        }
    }

    /* Enemy step (slower & fairer than Dig Dug: 255ms -> 220ms -> 195ms) */
    {
        uint32_t en_period = dd.stage >= 3u ? 195u : (dd.stage == 2u ? 220u : 255u);
        if ((uint32_t)(fm1_ms - dd.en_ms) >= en_period) {
            uint32_t i;
            uint8_t any_ghost = 0u;
            dd.en_ms = fm1_ms;
            redraw = 1u;

            for (i = 0u; i < DD_NENEM; i++) {
                if (dd.en[i].alive && dd.en[i].ghost) any_ghost = 1u;
            }

            for (i = 0u; i < DD_NENEM; i++) {
                uint8_t d, valid[4], vn = 0u, rev;
                if (!dd.en[i].alive || dd.en[i].inflate > 0u) continue;

                if (dd.en[i].ghost) {
                    /* Ghost moves slowly (every 2nd enemy tick) and exits ghost mode in tunnels */
                    dd.en[i].ghost_step ^= 1u;
                    if (dd.en[i].ghost_step == 0u) continue;
                    if (dd.en[i].x < dd.px) dd.en[i].x++;
                    else if (dd.en[i].x > dd.px) dd.en[i].x--;
                    else if (dd.en[i].y < dd.py) dd.en[i].y++;
                    else if (dd.en[i].y > dd.py) dd.en[i].y--;

                    if (dd.dirt[dd.en[i].y][dd.en[i].x] == 0u) {
                        dd.en[i].ghost = 0u;
                        dd.en[i].ghost_cd = 28u;
                    }
                } else {
                    rev = (uint8_t)((dd.en[i].dir + 2u) & 3u);
                    for (d = 0u; d < 4u; d++) {
                        int8_t nx = (int8_t)(dd.en[i].x + DX[d]);
                        int8_t ny = (int8_t)(dd.en[i].y + DY[d]);
                        if (d == rev) continue;
                        if (nx >= 0 && nx < (int8_t)DD_W && ny >= 1 && ny < (int8_t)DD_H && dd.dirt[ny][nx] == 0u) {
                            valid[vn++] = d;
                        }
                    }
                    if (vn == 0u) {
                        int8_t nx = (int8_t)(dd.en[i].x + DX[rev]);
                        int8_t ny = (int8_t)(dd.en[i].y + DY[rev]);
                        if (nx >= 0 && nx < (int8_t)DD_W && ny >= 1 && ny < (int8_t)DD_H && dd.dirt[ny][nx] == 0u) {
                            valid[vn++] = rev;
                        }
                    }
                    if (vn > 0u) {
                        uint8_t chosen = valid[arcade_rand() % vn];
                        /* Gentle chase bias inside tunnels */
                        if (vn > 1u && (arcade_rand() % 3u) == 0u) {
                            int32_t best = 9999;
                            for (d = 0u; d < vn; d++) {
                                int32_t nx = dd.en[i].x + DX[valid[d]];
                                int32_t ny = dd.en[i].y + DY[valid[d]];
                                int32_t dist = (nx > dd.px ? nx - dd.px : dd.px - nx) +
                                               (ny > dd.py ? ny - dd.py : dd.py - ny);
                                if (dist < best) { best = dist; chosen = valid[d]; }
                            }
                        }
                        dd.en[i].dir = chosen;
                        dd.en[i].x = (int8_t)(dd.en[i].x + DX[chosen]);
                        dd.en[i].y = (int8_t)(dd.en[i].y + DY[chosen]);
                    }

                    /* Rarely enter ghost mode (only 1 ghost at a time) */
                    if (dd.en[i].ghost_cd > 0u) dd.en[i].ghost_cd--;
                    else if (!any_ghost) {
                        dd.en[i].ghost = 1u;
                        dd.en[i].ghost_step = 0u;
                        any_ghost = 1u;
                    }
                }

                if (dd.invuln == 0u && dd.en[i].x == dd.px && dd.en[i].y == dd.py) {
                    dd_die();
                    return 0;
                }
            }
        }
    }

    if (redraw) dd_draw();
    return 0;
}
