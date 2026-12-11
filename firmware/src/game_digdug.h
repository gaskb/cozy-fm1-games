/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

enum { DD_TITLE = 0, DD_PLAY = 1, DD_PAUSE = 2, DD_OVER = 3 };

#define DD_W 15u
#define DD_H 13u
#define DD_CELL 16
#define DD_BY 28
#define DD_NENEM 4u
#define DD_NROCK 3u

static struct {
    uint8_t dirt[DD_H][DD_W]; /* 1 = dirt, 0 = tunnel */
    int8_t px, py;
    uint8_t dir, lives, stage, st, anim;
    uint8_t pump_t;           /* >0 while pump beam is visible */
    uint16_t score;
    uint32_t last_ms;
    struct { int8_t x, y; uint8_t dir, alive, kind, inflate; } en[DD_NENEM];
    struct { int8_t x, y; uint8_t active, falling, wobble; } rock[DD_NROCK];
} dd;

static uint16_t dd_layer_col(uint32_t r)
{
    if (r == 0u) return RGB(55, 165, 235);       /* sky */
    if (r <= 3u) return RGB(225, 155, 55);       /* light earth */
    if (r <= 6u) return RGB(195, 105, 35);       /* mid earth */
    if (r <= 9u) return RGB(150, 65, 25);        /* deep earth */
    return RGB(115, 35, 25);                     /* bedrock */
}

static void dd_init_stage(void)
{
    uint32_t r, c, i;
    for (r = 0u; r < DD_H; r++) {
        for (c = 0u; c < DD_W; c++) {
            dd.dirt[r][c] = (r == 0u) ? 0u : 1u;
        }
    }
    /* Central vertical shaft & player start */
    for (r = 0u; r <= 6u; r++) dd.dirt[r][7] = 0u;
    dd.dirt[6][6] = 0u; dd.dirt[6][8] = 0u;
    dd.px = 7; dd.py = 6; dd.dir = 0u; dd.pump_t = 0u;

    /* 4 enemy caves */
    static const int8_t EX[4] = {2, 12, 3, 11};
    static const int8_t EY[4] = {3, 4, 10, 9};
    for (i = 0u; i < DD_NENEM; i++) {
        dd.en[i].x = EX[i]; dd.en[i].y = EY[i];
        dd.en[i].dir = (i & 1u) ? 2u : 0u;
        dd.en[i].alive = 1u; dd.en[i].kind = (uint8_t)(i & 1u);
        dd.en[i].inflate = 0u;
        dd.dirt[EY[i]][EX[i]] = 0u;
        if (EX[i] > 1) dd.dirt[EY[i]][EX[i] - 1] = 0u;
        if (EX[i] < 13) dd.dirt[EY[i]][EX[i] + 1] = 0u;
    }

    /* 3 Rocks */
    static const int8_t RX[3] = {3, 11, 7};
    static const int8_t RY[3] = {2, 2, 9};
    for (i = 0u; i < DD_NROCK; i++) {
        dd.rock[i].x = RX[i]; dd.rock[i].y = RY[i];
        dd.rock[i].active = 1u; dd.rock[i].falling = 0u; dd.rock[i].wobble = 0u;
    }
}

static void dd_draw(void)
{
    static const int8_t DX[4] = {1, 0, -1, 0};
    static const int8_t DY[4] = {0, 1, 0, -1};
    uint32_t strip, r, c, i;
    char h1[12] = "SCR 0000", h2[12] = "L3  HI 0000";
    fmt_num(h1 + 4, dd.score, 4u);
    h2[1] = (char)('0' + (dd.lives % 10u));
    fmt_num(h2 + 7, save_data.hi_digdug > 9999u ? 9999u : save_data.hi_digdug, 4u);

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
                    cv_rect(px, py, DD_CELL, DD_CELL, RGB(16, 12, 14));
                }
            }
        }

        /* Rocks */
        for (i = 0u; i < DD_NROCK; i++) {
            int32_t rx, ry;
            if (!dd.rock[i].active) continue;
            rx = (int32_t)dd.rock[i].x * DD_CELL + (dd.rock[i].wobble ? ((dd.anim & 1u) ? 1 : -1) : 0);
            ry = DD_BY + (int32_t)dd.rock[i].y * DD_CELL - y_off;
            if (ry + DD_CELL > 0 && ry < 120) {
                cv_rect(rx + 2, ry + 2, 12, 12, RGB(150, 150, 165));
                cv_rect(rx + 4, ry + 4, 4, 4, RGB(195, 195, 210));
            }
        }

        /* Enemies (Pooka red / Fygar green, puff up when inflated) */
        for (i = 0u; i < DD_NENEM; i++) {
            int32_t ex, ey, pad;
            uint16_t col;
            if (!dd.en[i].alive) continue;
            ex = (int32_t)dd.en[i].x * DD_CELL;
            ey = DD_BY + (int32_t)dd.en[i].y * DD_CELL - y_off;
            if (ey + DD_CELL <= 0 || ey >= 120) continue;
            pad = (dd.en[i].inflate >= 2u) ? 0 : (dd.en[i].inflate == 1u) ? 1 : 3;
            col = dd.en[i].kind ? RGB(60, 215, 85) : RGB(240, 60, 60);
            cv_rect(ex + pad, ey + pad, DD_CELL - pad * 2, DD_CELL - pad * 2, col);
            cv_rect(ex + 4, ey + 4, 3, 3, RGB(255, 230, 70));
            cv_rect(ex + 9, ey + 4, 3, 3, RGB(255, 230, 70));
        }

        /* Dig Dug hero */
        {
            int32_t mx = (int32_t)dd.px * DD_CELL;
            int32_t my = DD_BY + (int32_t)dd.py * DD_CELL - y_off;
            if (my + DD_CELL > 0 && my < 120) {
                cv_rect(mx + 3, my + 2, 10, 12, C_WHITE);
                cv_rect(mx + 3, my + 6, 10, 4, RGB(60, 130, 255));
                cv_rect(mx + 5, my + 3, 6, 3, RGB(255, 210, 175));
            }
            /* Pump hose */
            if (dd.pump_t > 0u) {
                int32_t bx = mx + 6 + DX[dd.dir] * 14;
                int32_t by = my + 6 + DY[dd.dir] * 14;
                if (by >= 0 && by < 116) cv_rect(bx, by, 6, 6, RGB(255, 240, 90));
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
        dd.px = 7; dd.py = 6;
    } else {
        dd.lives = 0u;
        dd.st = DD_OVER;
        fm1_led_key(BTN_PLAY, 0);
        sfx_gameover();
        dd_draw();
        lcd_fill(20, 84, 200, 82, C_BLACK);
        draw_text_box(24, 90, 192, &FONT_L, "GAME OVER", RGB(255, 90, 90), 1);
        draw_text_box(24, 134, 192, &FONT_S, "PLAY: RETRY  HOME: MENU", C_WHITE, 1);
    }
}

static void dd_start(void)
{
    dd.score = 0u; dd.lives = 3u; dd.stage = 1u; dd.anim = 0u;
    dd.st = DD_PLAY; dd.last_ms = fm1_ms;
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
    draw_text_box(16, 38, 208, &FONT_L, "DIG DUG", RGB(255, 165, 55), 1);
    draw_text_box(16, 86, 208, &FONT_S, "C / C#-D# / D / E: DIG", C_WHITE, 1);
    draw_text_box(16, 108, 208, &FONT_S, "F / REC: AIR PUMP", RGB(255, 235, 90), 1);
    draw_text_box(16, 130, 208, &FONT_S, "DROP ROCKS ON ENEMIES!", RGB(160, 190, 230), 1);
    draw_text_box(16, 184, 208, &FONT_S, "PRESS PLAY TO START", RGB(120, 255, 140), 1);
}

static int digdug_tick(uint32_t down_btns, uint32_t down_keys, uint32_t keys_held, uint32_t btns_held, int32_t enc_turn)
{
    static const int8_t DX[4] = {1, 0, -1, 0};
    static const int8_t DY[4] = {0, 1, 0, -1};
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
        }
    }
    if (dd.st != DD_PLAY) return 0;

    /* Pump action (F or REC) */
    if ((down_keys & MASK_KEY_F) || (down_btns & (1u << BTN_REC))) {
        uint32_t i;
        int8_t tx1 = (int8_t)(dd.px + DX[dd.dir]), ty1 = (int8_t)(dd.py + DY[dd.dir]);
        int8_t tx2 = (int8_t)(dd.px + DX[dd.dir] * 2), ty2 = (int8_t)(dd.py + DY[dd.dir] * 2);
        dd.pump_t = 2u;
        sfx_blip(84u, 22u);
        for (i = 0u; i < DD_NENEM; i++) {
            if (!dd.en[i].alive) continue;
            if ((dd.en[i].x == tx1 && dd.en[i].y == ty1) || (dd.en[i].x == tx2 && dd.en[i].y == ty2)) {
                dd.en[i].inflate++;
                if (dd.en[i].inflate >= 3u) {
                    dd.en[i].alive = 0u;
                    dd.score += 200u;
                    if (dd.score > save_data.hi_digdug) { save_data.hi_digdug = dd.score; save_scores(); }
                    sfx_eat();
                }
                break;
            }
        }
    }

    if ((uint32_t)(fm1_ms - dd.last_ms) >= 150u) {
        uint32_t i, alive_cnt = 0u;
        int8_t mv = -1;
        dd.last_ms = fm1_ms;
        dd.anim++;
        if (dd.pump_t > 0u) dd.pump_t--;

        if ((keys_held & MASK_KEY_E) || (btns_held & (1u << BTN_OCT_UP)))   mv = 0;
        else if ((keys_held & MASK_KEY_D) || (btns_held & (1u << BTN_SEL))) mv = 1;
        else if ((keys_held & MASK_KEY_C) || (btns_held & (1u << BTN_OCT_DOWN))) mv = 2;
        else if ((keys_held & MASK_KEY_UP) || (btns_held & (1u << BTN_ENV))) mv = 3;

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
                        if (dd.score > save_data.hi_digdug) { save_data.hi_digdug = dd.score; save_scores(); }
                        sfx_blip(56u, 10u);
                    }
                }
            }
        }

        /* Rocks fall if dirt below is dug out */
        for (i = 0u; i < DD_NROCK; i++) {
            uint32_t e;
            if (!dd.rock[i].active) continue;
            if (!dd.rock[i].falling) {
                if (dd.rock[i].y + 1 < (int8_t)DD_H && dd.dirt[dd.rock[i].y + 1][dd.rock[i].x] == 0u) {
                    if (dd.rock[i].wobble < 3u) dd.rock[i].wobble++;
                    else { dd.rock[i].falling = 1u; dd.rock[i].wobble = 0u; }
                }
            } else {
                int8_t ny = (int8_t)(dd.rock[i].y + 1);
                if (ny >= (int8_t)DD_H || dd.dirt[ny][dd.rock[i].x]) {
                    dd.rock[i].active = 0u;
                    sfx_wall();
                } else {
                    dd.rock[i].y = ny;
                    if (dd.px == dd.rock[i].x && dd.py == dd.rock[i].y) { dd_die(); return 0; }
                    for (e = 0u; e < DD_NENEM; e++) {
                        if (dd.en[e].alive && dd.en[e].x == dd.rock[i].x && dd.en[e].y == dd.rock[i].y) {
                            dd.en[e].alive = 0u;
                            dd.score += 400u;
                            if (dd.score > save_data.hi_digdug) { save_data.hi_digdug = dd.score; save_scores(); }
                            sfx_eat();
                        }
                    }
                }
            }
        }

        /* Move enemies */
        for (i = 0u; i < DD_NENEM; i++) {
            if (!dd.en[i].alive) continue;
            alive_cnt++;
            if (dd.en[i].inflate > 0u) {
                if ((dd.anim & 3u) == 0u) dd.en[i].inflate--;
                continue;
            }
            if ((dd.anim & 1u) == 0u) {
                uint8_t d, valid[4], vn = 0u;
                for (d = 0u; d < 4u; d++) {
                    int8_t nx = (int8_t)(dd.en[i].x + DX[d]), ny = (int8_t)(dd.en[i].y + DY[d]);
                    if (nx >= 0 && nx < (int8_t)DD_W && ny >= 1 && ny < (int8_t)DD_H && dd.dirt[ny][nx] == 0u) {
                        valid[vn++] = d;
                    }
                }
                if (vn > 0u && (arcade_rand() % 6u) != 0u) {
                    dd.en[i].dir = valid[arcade_rand() % vn];
                    dd.en[i].x = (int8_t)(dd.en[i].x + DX[dd.en[i].dir]);
                    dd.en[i].y = (int8_t)(dd.en[i].y + DY[dd.en[i].dir]);
                } else {
                    /* Ghost-phase through dirt toward player */
                    if (dd.en[i].x < dd.px) dd.en[i].x++;
                    else if (dd.en[i].x > dd.px) dd.en[i].x--;
                    else if (dd.en[i].y < dd.py) dd.en[i].y++;
                    else if (dd.en[i].y > dd.py) dd.en[i].y--;
                }
            }
            if (dd.en[i].x == dd.px && dd.en[i].y == dd.py) { dd_die(); return 0; }
        }

        if (alive_cnt == 0u) {
            dd.stage++;
            dd.score += 300u;
            if (dd.score > save_data.hi_digdug) { save_data.hi_digdug = dd.score; save_scores(); }
            dd_init_stage();
            sfx_line();
        }
        dd_draw();
    }
    return 0;
}
