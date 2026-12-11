/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

enum { CRC_TITLE = 0, CRC_PLAY = 1, CRC_PAUSE = 2, CRC_OVER = 3 };

#define CRC_GROUND_Y 188
#define CRC_CHAR_X   52
#define CRC_MAX_RING 3u
#define CRC_MAX_POT  2u

static struct {
    int32_t y, vy;         /* Q8 vertical offset from ground (0 = on ground, negative = up) */
    int32_t world_x;       /* 0..1000 (1000 = 100m goal podium) */
    uint16_t score;
    uint8_t lives, stage, st, anim, music_on;
    uint32_t last_ms;
    struct { int16_t x; uint8_t small, active, cleared; } ring[CRC_MAX_RING];
    struct { int16_t x; uint8_t active, cleared; } pot[CRC_MAX_POT];
    uint16_t ring_cd, pot_cd;
} crc;

static void crc_draw_lion_charlie(int32_t x, int32_t y_base, uint8_t anim, uint8_t airborne)
{
    /* Lion body (golden) */
    cv_rect(x, y_base - 14, 24, 9, RGB(230, 155, 40));
    /* Lion mane & head */
    cv_rect(x + 20, y_base - 18, 10, 12, RGB(170, 75, 25));
    cv_rect(x + 23, y_base - 16, 7, 8, RGB(240, 175, 55));
    cv_rect(x + 27, y_base - 15, 2, 2, C_BLACK);
    /* Tail */
    cv_rect(x - 4, y_base - 14, 4, 3, RGB(230, 155, 40));
    /* Legs */
    if (airborne || (anim & 1u)) {
        cv_rect(x + 1, y_base - 5, 4, 5, RGB(210, 135, 30));
        cv_rect(x + 19, y_base - 5, 4, 5, RGB(210, 135, 30));
    } else {
        cv_rect(x + 5, y_base - 5, 4, 5, RGB(210, 135, 30));
        cv_rect(x + 15, y_base - 5, 4, 5, RGB(210, 135, 30));
    }
    /* Charlie (red suit, white face, blue hat) */
    cv_rect(x + 7, y_base - 24, 9, 10, RGB(230, 45, 55));
    cv_rect(x + 8, y_base - 30, 7, 6, RGB(255, 220, 185));
    cv_rect(x + 12, y_base - 28, 2, 2, C_BLACK);
    cv_rect(x + 7, y_base - 33, 9, 3, RGB(60, 140, 255));
}

static void crc_draw(void)
{
    uint32_t strip, i;
    char h1[12] = "SCR 0000", h2[12] = "L3  HI 0000";
    fmt_num(h1 + 4, crc.score, 4u);
    h2[1] = (char)('0' + (crc.lives % 10u));
    fmt_num(h2 + 7, save_data.hi_circus > 9999u ? 9999u : save_data.hi_circus, 4u);

    for (strip = 0u; strip < 2u; strip++) {
        int32_t y_off = (int32_t)(strip * 120u);
        cv_begin(240, 120, RGB(18, 18, 42));

        if (strip == 0u) {
            /* Circus tent canopy stripes */
            for (i = 0u; i < 12u; i++) {
                int32_t tx = (int32_t)i * 22 - ((crc.world_x >> 1) % 22);
                cv_rect(tx, 24, 11, 22, RGB(210, 40, 45));
                cv_rect(tx + 11, 24, 11, 22, RGB(240, 235, 220));
            }
            /* Audience stands */
            cv_rect(0, 46, 240, 38, RGB(50, 32, 62));
            for (i = 0u; i < 20u; i++) {
                int32_t cx = (int32_t)i * 12 + 2;
                int32_t cy = 54 + (int32_t)((i * 7u) % 3u) * 9;
                uint16_t cc = ((i + (crc.anim >> 2)) & 1u) ? RGB(255, 200, 120) : RGB(120, 200, 255);
                cv_rect(cx, cy, 5, 5, cc);
            }
            cv_rect(0, 84, 240, 4, RGB(230, 190, 60));

            /* HUD */
            cv_rect(0, 0, 240, 24, C_BLACK);
            cv_text(6, 4, &FONT_S, h1, RGB(255, 220, 80));
            cv_text(132, 4, &FONT_S, h2, RGB(255, 215, 70));
        }

        if (strip == 1u) {
            int32_t gy = CRC_GROUND_Y - y_off;
            int32_t m;
            /* Arena floor */
            cv_rect(0, gy, 240, 52, RGB(185, 130, 65));
            cv_rect(0, gy, 240, 3, RGB(235, 195, 110));

            /* Distance markers every 100 world units (10m) */
            for (m = 0; m <= 10; m++) {
                int32_t sx = CRC_CHAR_X + (m * 100 - crc.world_x) * 2;
                if (sx > -30 && sx < 250) {
                    char lbl[5] = "000M";
                    fmt_num(lbl, (uint16_t)((10 - m) * 10), 3u);
                    lbl[3] = 'M';
                    cv_rect(sx, gy + 12, 34, 16, RGB(30, 30, 50));
                    cv_text(sx + 2, gy + 12, &FONT_S, lbl, C_WHITE);
                }
            }

            /* Goal podium at world_x == 1000 */
            {
                int32_t gx = CRC_CHAR_X + (1000 - crc.world_x) * 2;
                if (gx > -40 && gx < 250) {
                    cv_rect(gx, gy - 22, 36, 22, RGB(230, 45, 55));
                    cv_rect(gx + 3, gy - 25, 30, 4, RGB(255, 220, 60));
                }
            }

            /* Fire pots */
            for (i = 0u; i < CRC_MAX_POT; i++) {
                int32_t px, fl;
                if (!crc.pot[i].active) continue;
                px = crc.pot[i].x;
                fl = (crc.anim & 1u) ? 9 : 6;
                cv_rect(px, gy - 12, 16, 12, RGB(180, 65, 30));
                cv_rect(px + 2, gy - 12 - fl, 12, fl, RGB(255, 145, 30));
                cv_rect(px + 5, gy - 12 - fl - 3, 6, 4, RGB(255, 235, 70));
            }

            /* Back half of flaming rings */
            for (i = 0u; i < CRC_MAX_RING; i++) {
                int32_t rx, rh, ry;
                if (!crc.ring[i].active) continue;
                rx = crc.ring[i].x;
                rh = crc.ring[i].small ? 44 : 58;
                ry = gy - 18 - rh;
                cv_rect(rx, ry, 5, rh, RGB(255, 110, 25));
                cv_rect(rx + 2, ry, 10, 5, RGB(255, 220, 60));
                cv_rect(rx + 2, ry + rh - 5, 10, 5, RGB(255, 120, 25));
            }

            /* Lion + Charlie */
            crc_draw_lion_charlie(CRC_CHAR_X, gy + (crc.y >> 8), crc.anim, crc.y < 0 ? 1u : 0u);

            /* Front half of flaming rings (for depth!) */
            for (i = 0u; i < CRC_MAX_RING; i++) {
                int32_t rx, rh, ry;
                if (!crc.ring[i].active) continue;
                rx = crc.ring[i].x;
                rh = crc.ring[i].small ? 44 : 58;
                ry = gy - 18 - rh;
                cv_rect(rx + 9, ry, 5, rh, RGB(255, 150, 35));
            }
        }
        cv_blit(0, y_off);
    }
}

static void crc_reset_stage(void)
{
    uint32_t i;
    crc.y = 0; crc.vy = 0; crc.world_x = 0;
    crc.ring_cd = 25u; crc.pot_cd = 65u;
    for (i = 0u; i < CRC_MAX_RING; i++) crc.ring[i].active = 0u;
    for (i = 0u; i < CRC_MAX_POT; i++)  crc.pot[i].active = 0u;
}

static void crc_die(void)
{
    sfx_crash();
    if (crc.lives > 1u) {
        crc.lives--;
        crc_reset_stage();
    } else {
        crc.lives = 0u;
        crc.st = CRC_OVER;
        bgm_set(0u);
        fm1_led_key(BTN_PLAY, 0);
        sfx_gameover();
        crc_draw();
        lcd_fill(20, 84, 200, 82, C_BLACK);
        draw_text_box(24, 90, 192, &FONT_L, "GAME OVER", RGB(255, 90, 90), 1);
        draw_text_box(24, 134, 192, &FONT_S, "PLAY: RETRY  HOME: MENU", C_WHITE, 1);
    }
}

static void crc_start(void)
{
    crc.score = 0u; crc.lives = 3u; crc.stage = 1u;
    crc.st = CRC_PLAY; crc.last_ms = fm1_ms;
    crc_reset_stage();
    fm1_led_key(BTN_PLAY, 1);
    bgm_set(crc.music_on ? 5u : 0u);
    sfx_start();
    crc_draw();
}

static void circus_enter(void)
{
    bgm_set(0u);
    crc.st = CRC_TITLE;
    crc.music_on = 1u;
    fm1_led_key(BTN_PLAY, 0);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(12, 34, 216, &FONT_L, "CIRCUS", RGB(255, 90, 70), 1);
    draw_text_box(12, 72, 216, &FONT_S, "CHARLIE ON LION", RGB(255, 220, 70), 1);
    draw_text_box(12, 106, 216, &FONT_S, "C / E: MOVE   C#-F: JUMP", C_WHITE, 1);
    draw_text_box(12, 128, 216, &FONT_S, "FX: MUSIC   HOME: MENU", RGB(160, 190, 230), 1);
    draw_text_box(12, 186, 216, &FONT_S, "PRESS PLAY TO START", RGB(120, 255, 140), 1);
}

static int circus_tick(uint32_t down_btns, uint32_t down_keys, uint32_t keys_held, uint32_t btns_held, int32_t enc_turn)
{
    (void)enc_turn;
    if (down_btns & (1u << BTN_HOME)) { bgm_set(0u); fm1_led_key(BTN_PLAY, 0); return 1; }
    if (down_btns & (1u << BTN_FX)) {
        crc.music_on ^= 1u;
        if (crc.st == CRC_PLAY) bgm_set(crc.music_on ? 5u : 0u);
    }
    if (crc.st == CRC_TITLE || crc.st == CRC_OVER) {
        if ((down_btns & (1u << BTN_PLAY)) || down_keys) crc_start();
        return 0;
    }
    if (down_btns & (1u << BTN_PLAY)) {
        if (crc.y == 0) { crc.vy = -1950; sfx_blip(80u, 30u); }
    }
    if (crc.st != CRC_PLAY) return 0;

    if ((down_keys & (MASK_KEY_UP | MASK_KEY_F)) || (down_btns & (1u << BTN_ENV))) {
        if (crc.y == 0) { crc.vy = -1950; sfx_blip(80u, 30u); }
    }

    if ((uint32_t)(fm1_ms - crc.last_ms) >= 26u) {
        uint32_t i;
        int32_t move = 0;
        int32_t char_y_px;
        crc.last_ms = fm1_ms;
        crc.anim++;

        if ((keys_held & MASK_KEY_E) || (btns_held & (1u << BTN_OCT_UP))) move = 2;
        else if ((keys_held & MASK_KEY_C) || (btns_held & (1u << BTN_OCT_DOWN))) move = -1;
        crc.world_x += move;
        if (crc.world_x < 0) crc.world_x = 0;

        /* Goal reached! */
        if (crc.world_x >= 1000) {
            crc.score = (uint16_t)(crc.score + 500u);
            if (crc.score > save_data.hi_circus) { save_data.hi_circus = crc.score; save_scores(); }
            crc.stage++;
            sfx_line();
            crc_reset_stage();
        }

        /* Jump physics */
        if (crc.y < 0 || crc.vy < 0) {
            crc.y += crc.vy;
            crc.vy += 120;
            if (crc.y >= 0) { crc.y = 0; crc.vy = 0; }
        }
        char_y_px = CRC_GROUND_Y + (crc.y >> 8);

        /* Spawn flaming rings */
        if (crc.ring_cd > 0u) crc.ring_cd--;
        else if (crc.world_x < 920) {
            for (i = 0u; i < CRC_MAX_RING; i++) {
                if (!crc.ring[i].active) {
                    crc.ring[i].active = 1u;
                    crc.ring[i].x = 246;
                    crc.ring[i].small = (arcade_rand() % 4u == 0u) ? 1u : 0u;
                    crc.ring[i].cleared = 0u;
                    crc.ring_cd = (uint16_t)(52u + (arcade_rand() % 35u));
                    break;
                }
            }
        }

        /* Spawn fire pots */
        if (crc.pot_cd > 0u) crc.pot_cd--;
        else if (crc.world_x < 920) {
            for (i = 0u; i < CRC_MAX_POT; i++) {
                if (!crc.pot[i].active) {
                    crc.pot[i].active = 1u;
                    crc.pot[i].x = 248;
                    crc.pot[i].cleared = 0u;
                    crc.pot_cd = (uint16_t)(75u + (arcade_rand() % 45u));
                    break;
                }
            }
        }

        /* Update rings & check jump-through */
        for (i = 0u; i < CRC_MAX_RING; i++) {
            int32_t spd = 2 + (int32_t)(crc.stage > 3u ? 2u : (crc.stage - 1u)) + (move > 0 ? 1 : 0);
            if (!crc.ring[i].active) continue;
            crc.ring[i].x -= (int16_t)spd;
            if (crc.ring[i].x < -20) { crc.ring[i].active = 0u; continue; }

            if (crc.ring[i].x <= CRC_CHAR_X + 20 && crc.ring[i].x + 12 >= CRC_CHAR_X + 6) {
                int32_t rh = crc.ring[i].small ? 44 : 58;
                int32_t ring_bot = CRC_GROUND_Y - 18;
                int32_t ring_top = ring_bot - rh;
                /* Must be jumping through the opening (not on ground touching bottom fire) */
                if (char_y_px > ring_bot - 4 || char_y_px - 28 < ring_top + 4) {
                    crc_die();
                    if (crc.st != CRC_PLAY) return 0;
                    break;
                } else if (!crc.ring[i].cleared) {
                    crc.ring[i].cleared = 1u;
                    crc.score = (uint16_t)(crc.score + (crc.ring[i].small ? 200u : 100u));
                    if (crc.score > save_data.hi_circus) { save_data.hi_circus = crc.score; save_scores(); }
                    sfx_eat();
                }
            }
        }

        /* Update fire pots */
        for (i = 0u; i < CRC_MAX_POT; i++) {
            if (!crc.pot[i].active) continue;
            crc.pot[i].x -= (int16_t)(move * 2);
            if (crc.pot[i].x < -24) { crc.pot[i].active = 0u; continue; }
            if (crc.pot[i].x <= CRC_CHAR_X + 20 && crc.pot[i].x + 14 >= CRC_CHAR_X + 4) {
                if (char_y_px > CRC_GROUND_Y - 16) {
                    crc_die();
                    if (crc.st != CRC_PLAY) return 0;
                    break;
                } else if (!crc.pot[i].cleared) {
                    crc.pot[i].cleared = 1u;
                    crc.score = (uint16_t)(crc.score + 50u);
                    if (crc.score > save_data.hi_circus) { save_data.hi_circus = crc.score; save_scores(); }
                    sfx_blip(88u, 25u);
                }
            }
        }

        crc_draw();
    }
    return 0;
}
