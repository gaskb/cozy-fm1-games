/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

enum { CRC_TITLE = 0, CRC_PLAY = 1, CRC_OVER = 2 };

#define CRC_GROUND_Y  194
#define CRC_CHAR_X    56
#define CRC_GOAL_X    2400
#define CRC_MAX_RING  3u
#define CRC_NPOTS     8u

/* Deterministic fire pot positions along the 100m (2400px) track */
static const int16_t CRC_POT_X[CRC_NPOTS] = {
    260, 540, 820, 1100, 1380, 1660, 1940, 2200
};

static struct {
    int32_t world_x;       /* player world X in px (0..CRC_GOAL_X) */
    int32_t y, vy;         /* Q8 vertical offset from ground (0=ground, <0=air) */
    int32_t jump_vx;       /* locked horizontal speed during a jump */
    uint16_t score;
    uint8_t lives, stage, st, anim, music_on, invuln;
    uint8_t pot_cleared[CRC_NPOTS];
    uint32_t last_ms;
    struct {
        int32_t wx;        /* world X */
        uint8_t small, active, cleared, bag;
    } ring[CRC_MAX_RING];
    uint16_t ring_cd;
} crc;

static void crc_draw_lion_charlie(int32_t x, int32_t y_base, uint8_t anim, uint8_t airborne)
{
    /* Lion body (compact 24x26 sprite) */
    cv_rect(x, y_base - 11, 20, 7, RGB(235, 160, 45));
    /* Lion mane & head */
    cv_rect(x + 17, y_base - 14, 8, 9, RGB(175, 75, 25));
    cv_rect(x + 19, y_base - 12, 6, 6, RGB(245, 185, 60));
    cv_rect(x + 22, y_base - 11, 2, 2, C_BLACK);
    /* Tail */
    cv_rect(x - 3, y_base - 12, 4, 2, RGB(235, 160, 45));
    /* Legs */
    if (airborne) {
        cv_rect(x - 1, y_base - 4, 4, 4, RGB(210, 135, 30));
        cv_rect(x + 17, y_base - 4, 4, 4, RGB(210, 135, 30));
    } else if ((anim >> 1) & 1u) {
        cv_rect(x + 1, y_base - 4, 4, 4, RGB(210, 135, 30));
        cv_rect(x + 15, y_base - 4, 4, 4, RGB(210, 135, 30));
    } else {
        cv_rect(x + 5, y_base - 4, 4, 4, RGB(210, 135, 30));
        cv_rect(x + 11, y_base - 4, 4, 4, RGB(210, 135, 30));
    }
    /* Charlie (red suit, face, blue cap) */
    cv_rect(x + 6, y_base - 19, 8, 8, RGB(235, 45, 55));
    cv_rect(x + 7, y_base - 24, 6, 5, RGB(255, 220, 185));
    cv_rect(x + 11, y_base - 23, 2, 2, C_BLACK);
    cv_rect(x + 6, y_base - 26, 8, 2, RGB(60, 145, 255));
}

static void crc_draw_ring_half(int32_t sx, int32_t y_off, uint8_t small, uint8_t bag, uint8_t front, uint8_t anim)
{
    int32_t rh = small ? 72 : 84;
    int32_t rbot = (small ? (CRC_GROUND_Y - 10) : (CRC_GROUND_Y - 8)) - y_off;
    int32_t rtop = rbot - rh;
    uint16_t flame_a = (anim & 2u) ? RGB(255, 225, 65) : RGB(255, 135, 30);
    uint16_t flame_b = (anim & 2u) ? RGB(255, 120, 25) : RGB(255, 210, 55);

    if (rbot < -10 || rtop > 130) return;

    if (!front) {
        /* Back arc + top/bottom glowing fire rims */
        cv_rect(sx, rtop + 4, 4, rh - 8, RGB(220, 75, 20));
        cv_rect(sx + 2, rtop, 12, 5, flame_a);
        cv_rect(sx + 4, rtop - 3, 8, 3, flame_b);
        cv_rect(sx + 2, rbot - 5, 12, 5, flame_a);
        cv_rect(sx + 4, rbot, 8, 3, flame_b);
        /* Hanging bonus money bag inside small ring */
        if (bag) {
            cv_rect(sx + 6, rtop + 5, 2, 8, RGB(200, 180, 100));
            cv_rect(sx + 3, rtop + 13, 8, 9, RGB(255, 215, 50));
            cv_rect(sx + 5, rtop + 15, 4, 4, RGB(180, 120, 20));
        }
    } else {
        /* Front rim for 3D pass-through depth */
        cv_rect(sx + 11, rtop + 4, 4, rh - 8, flame_b);
    }
}

static void crc_draw(void)
{
    uint32_t strip, i;
    int32_t cam_x = crc.world_x - CRC_CHAR_X;
    char h1[12] = "SCR 0000", h2[12] = "L3  HI 0000";
    if (cam_x < 0) cam_x = 0;

    fmt_num(h1 + 4, crc.score, 4u);
    h2[1] = (char)('0' + (crc.lives % 10u));
    fmt_num(h2 + 7, save_data.hi[GID_CIRCUS] > 9999u ? 9999u : save_data.hi[GID_CIRCUS], 4u);

    for (strip = 0u; strip < 2u; strip++) {
        int32_t y_off = (int32_t)(strip * 120u);
        int32_t gy = CRC_GROUND_Y - y_off;
        cv_begin(240, 120, RGB(16, 16, 38));

        if (strip == 0u) {
            /* Circus tent canopy */
            for (i = 0u; i < 13u; i++) {
                int32_t tx = (int32_t)i * 22 - ((cam_x >> 2) % 22);
                cv_rect(tx, 24, 11, 20, RGB(205, 40, 45));
                cv_rect(tx + 11, 24, 11, 20, RGB(240, 235, 215));
            }
            /* Audience stands */
            cv_rect(0, 44, 240, 34, RGB(46, 30, 58));
            for (i = 0u; i < 20u; i++) {
                int32_t cx = (int32_t)i * 12 + 3;
                int32_t cy = 50 + (int32_t)((i * 7u) % 3u) * 8;
                uint16_t cc = ((i + (crc.anim >> 3)) & 1u) ? RGB(255, 200, 120) : RGB(120, 205, 255);
                cv_rect(cx, cy, 4, 5, cc);
            }
            cv_rect(0, 78, 240, 4, RGB(225, 185, 55));

            /* HUD */
            cv_rect(0, 0, 240, 24, C_BLACK);
            cv_text(6, 4, &FONT_S, h1, RGB(255, 220, 80));
            cv_text(132, 4, &FONT_S, h2, RGB(255, 215, 70));
        }

        if (strip == 1u) {
            int32_t m;
            /* Arena floor */
            cv_rect(0, gy, 240, 50, RGB(180, 125, 60));
            cv_rect(0, gy, 240, 3, RGB(235, 195, 110));

            /* 10m distance markers */
            for (m = 0; m <= 10; m++) {
                int32_t sx = m * 240 - cam_x;
                if (sx > -36 && sx < 248) {
                    char lbl[5] = "000M";
                    fmt_num(lbl, (uint16_t)((10 - m) * 10), 3u);
                    lbl[3] = 'M';
                    cv_rect(sx, gy + 10, 34, 15, RGB(28, 28, 48));
                    cv_text(sx + 2, gy + 10, &FONT_S, lbl, C_WHITE);
                }
            }

            /* Goal podium at 100m */
            {
                int32_t gx = CRC_GOAL_X - cam_x;
                if (gx > -40 && gx < 250) {
                    cv_rect(gx, gy - 20, 36, 20, RGB(225, 45, 55));
                    cv_rect(gx + 3, gy - 24, 30, 4, RGB(255, 220, 60));
                }
            }

            /* Fire pots (fixed to floor) */
            for (i = 0u; i < CRC_NPOTS; i++) {
                int32_t px = (int32_t)CRC_POT_X[i] - cam_x;
                int32_t fl = (crc.anim & 2u) ? 7 : 5;
                if (px < -20 || px > 248) continue;
                cv_rect(px, gy - 10, 16, 10, RGB(175, 65, 30));
                cv_rect(px + 2, gy - 10 - fl, 12, fl, RGB(255, 145, 30));
                cv_rect(px + 5, gy - 10 - fl - 2, 6, 3, RGB(255, 235, 70));
            }
        }

        /* Back half of flaming hoops (drawn across BOTH strips so top never clips!) */
        for (i = 0u; i < CRC_MAX_RING; i++) {
            int32_t sx;
            if (!crc.ring[i].active) continue;
            sx = crc.ring[i].wx - cam_x;
            if (sx < -24 || sx > 256) continue;
            crc_draw_ring_half(sx, y_off, crc.ring[i].small, crc.ring[i].bag, 0u, crc.anim);
        }

        /* Lion + Charlie (drawn across BOTH strips, blinks when invulnerable) */
        if (crc.invuln == 0u || (crc.anim & 2u) == 0u) {
            int32_t char_sx = crc.world_x - cam_x;
            int32_t char_sy = gy + (crc.y >> 8);
            if (char_sy > -30 && char_sy < 155) {
                crc_draw_lion_charlie(char_sx, char_sy, crc.anim, crc.y < 0 ? 1u : 0u);
            }
        }

        /* Front half of flaming hoops for 3D depth */
        for (i = 0u; i < CRC_MAX_RING; i++) {
            int32_t sx;
            if (!crc.ring[i].active) continue;
            sx = crc.ring[i].wx - cam_x;
            if (sx < -24 || sx > 256) continue;
            crc_draw_ring_half(sx, y_off, crc.ring[i].small, 0u, 1u, crc.anim);
        }

        cv_blit(0, y_off);
    }
}

static void crc_clear_rings(void)
{
    uint32_t i;
    for (i = 0u; i < CRC_MAX_RING; i++) crc.ring[i].active = 0u;
    crc.ring_cd = 40u;
}

static void crc_reset_stage(void)
{
    uint32_t i;
    crc.world_x = 0; crc.y = 0; crc.vy = 0; crc.jump_vx = 0;
    crc.invuln = 30u;
    for (i = 0u; i < CRC_NPOTS; i++) crc.pot_cleared[i] = 0u;
    crc_clear_rings();
}

static void crc_die(void)
{
    sfx_crash();
    if (crc.lives > 1u) {
        crc.lives--;
        /* Respawn at last 20m (480px) checkpoint with invulnerability */
        crc.world_x = (crc.world_x / 480) * 480;
        crc.y = 0; crc.vy = 0; crc.jump_vx = 0;
        crc.invuln = 50u;
        crc_clear_rings();
    } else {
        crc.lives = 0u;
        crc.st = CRC_OVER;
        bgm_set(0u);
        fm1_led_key(BTN_PLAY, 0);
        sfx_gameover();
    arcade_save_when_silent();
        crc_draw();
        lcd_fill(20, 84, 200, 82, C_BLACK);
        draw_text_box(24, 90, 192, &FONT_L, "GAME OVER", RGB(255, 90, 90), 1);
        draw_text_box(24, 134, 192, &FONT_S, "PLAY: RETRY  HOME: MENU", C_WHITE, 1);
    }
}

static void crc_start(void)
{
    crc.score = 0u; crc.lives = 3u; crc.stage = 1u; crc.anim = 0u;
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
    draw_text_box(12, 106, 216, &FONT_S, "C / E: RUN   C#-F/PLAY: JUMP", C_WHITE, 1);
    draw_text_box(12, 128, 216, &FONT_S, "FX: MUSIC   HOME: MENU", RGB(160, 190, 230), 1);
    draw_text_box(12, 186, 216, &FONT_S, "PRESS PLAY TO START", RGB(120, 255, 140), 1);
}

static int circus_tick(const arcade_input_t *in)
{
    uint32_t down_btns = in->down_btns, down_keys = in->down_keys;
    uint32_t keys_held = in->held_keys, btns_held = in->held_btns;
    int32_t enc_turn = in->turn;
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
    if (crc.st != CRC_PLAY) return 0;

    /* Jump trigger (C#/D#/F/PLAY/ENV) */
    if ((down_keys & (MASK_KEY_UP | MASK_KEY_F)) ||
        (down_btns & ((1u << BTN_PLAY) | (1u << BTN_ENV)))) {
        if (crc.y == 0) {
            crc.vy = -1400;
            if ((keys_held & MASK_KEY_E) || (btns_held & (1u << BTN_OCT_UP))) crc.jump_vx = 3;
            else if ((keys_held & MASK_KEY_C) || (btns_held & (1u << BTN_OCT_DOWN))) crc.jump_vx = -2;
            else crc.jump_vx = 1;
            sfx_blip(80u, 28u);
        }
    }

    if ((uint32_t)(fm1_ms - crc.last_ms) >= 30u) {
        uint32_t i;
        int32_t cam_x, feet_y;
        crc.last_ms = fm1_ms;
        crc.anim++;
        if (crc.invuln > 0u) crc.invuln--;

        /* Horizontal movement (locked momentum in air, responsive on ground) */
        if (crc.y < 0 || crc.vy < 0) {
            crc.world_x += crc.jump_vx;
        } else {
            if ((keys_held & MASK_KEY_E) || (btns_held & (1u << BTN_OCT_UP))) crc.world_x += 3;
            else if ((keys_held & MASK_KEY_C) || (btns_held & (1u << BTN_OCT_DOWN))) crc.world_x -= 2;
        }
        if (crc.world_x < 0) crc.world_x = 0;

        /* Goal podium reached! */
        if (crc.world_x >= CRC_GOAL_X) {
            crc.score = (uint16_t)(crc.score + 500u);
            if (crc.score > save_data.hi[GID_CIRCUS]) { save_data.hi[GID_CIRCUS] = crc.score; scores_dirty = 1u; }
            crc.stage++;
            sfx_line();
            crc_reset_stage();
            crc_draw();
            return 0;
        }

        /* Jump arc physics (peak ~42px, ~30 frames hang time) */
        if (crc.y < 0 || crc.vy < 0) {
            crc.y += crc.vy;
            crc.vy += 92;
            if (crc.y >= 0) { crc.y = 0; crc.vy = 0; crc.jump_vx = 0; }
        }
        feet_y = CRC_GROUND_Y + (crc.y >> 8);
        cam_x = crc.world_x - CRC_CHAR_X;
        if (cam_x < 0) cam_x = 0;

        /* Spawn flaming hoops cleanly ahead of the camera, avoiding fire pots */
        if (crc.ring_cd > 0u) {
            crc.ring_cd--;
        } else if (crc.world_x < CRC_GOAL_X - 240) {
            int32_t spawn_wx = cam_x + 256;
            uint8_t too_close = 0u;
            for (i = 0u; i < CRC_NPOTS; i++) {
                int32_t d = spawn_wx - (int32_t)CRC_POT_X[i];
                if (d < 0) d = -d;
                if (d < 56) too_close = 1u;
            }
            if (too_close) {
                crc.ring_cd = 10u;
            } else {
                for (i = 0u; i < CRC_MAX_RING; i++) {
                    if (!crc.ring[i].active) {
                        crc.ring[i].active = 1u;
                        crc.ring[i].wx = spawn_wx;
                        crc.ring[i].small = (arcade_rand() % 4u == 0u) ? 1u : 0u;
                        crc.ring[i].bag = crc.ring[i].small;
                        crc.ring[i].cleared = 0u;
                        crc.ring_cd = (uint16_t)(65u + (arcade_rand() % 35u));
                        break;
                    }
                }
            }
        }

        /* Update hoops & check pass-through */
        for (i = 0u; i < CRC_MAX_RING; i++) {
            int32_t spd = 2 + (crc.stage >= 3u ? 1 : 0);
            int32_t dx;
            if (!crc.ring[i].active) continue;
            crc.ring[i].wx -= spd;
            if (crc.ring[i].wx < cam_x - 36) { crc.ring[i].active = 0u; continue; }

            /* Center of lion (world_x + 12) crossing center of hoop (wx + 7) */
            dx = (crc.ring[i].wx + 7) - (crc.world_x + 12);
            if (dx >= -5 && dx <= 5) {
                int32_t rbot = crc.ring[i].small ? (CRC_GROUND_Y - 10) : (CRC_GROUND_Y - 8);
                if (feet_y > rbot - 2) {
                    /* Player is still on the ground -> burned by bottom flame */
                    if (crc.invuln == 0u) {
                        crc_die();
                        if (crc.st != CRC_PLAY) return 0;
                        break;
                    }
                } else if (!crc.ring[i].cleared) {
                    /* Cleanly jumped through the hoop! */
                    uint16_t pts = 100u;
                    crc.ring[i].cleared = 1u;
                    if (crc.ring[i].bag) {
                        crc.ring[i].bag = 0u;
                        pts = 300u;
                    }
                    crc.score = (uint16_t)(crc.score + pts);
                    if (crc.score > save_data.hi[GID_CIRCUS]) { save_data.hi[GID_CIRCUS] = crc.score; scores_dirty = 1u; }
                    sfx_eat();
                }
            }
        }

        /* Check fixed fire pots */
        for (i = 0u; i < CRC_NPOTS; i++) {
            int32_t px = (int32_t)CRC_POT_X[i];
            if (px <= crc.world_x + 19 && px + 14 >= crc.world_x + 4) {
                if (feet_y > CRC_GROUND_Y - 13) {
                    if (crc.invuln == 0u) {
                        crc_die();
                        if (crc.st != CRC_PLAY) return 0;
                        break;
                    }
                } else if (!crc.pot_cleared[i]) {
                    crc.pot_cleared[i] = 1u;
                    crc.score = (uint16_t)(crc.score + 50u);
                    if (crc.score > save_data.hi[GID_CIRCUS]) { save_data.hi[GID_CIRCUS] = crc.score; scores_dirty = 1u; }
                    sfx_blip(88u, 22u);
                }
            }
        }

        crc_draw();
    }
    return 0;
}
