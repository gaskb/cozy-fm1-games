/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

enum { LB_TITLE = 0, LB_PLAY = 1, LB_PAUSE = 2, LB_OVER = 3 };

#define LB_W 15u
#define LB_H 15u
#define LB_CELL 14
#define LB_BX 15
#define LB_BY 26

/* '#' wall, '.' flower, 'x' skull, 'H' bonus heart, 'G' rotating gate (starts horiz), 'V' rotating gate (starts vert), ' ' empty */
static const char *const LB_MAP[LB_H] = {
    "###############",
    "#....#...#....#",
    "#.G#.#.#.#.#G.#",
    "#....#.H.#....#",
    "###.###.###.###",
    "#..x.......x..#",
    "#.#.V## ##V.#.#",
    "#...#     #...#",
    "#.#.V#####V.#.#",
    "#..H.......H..#",
    "###.###.###.###",
    "#....#...#....#",
    "#.G#.#.#.#.#G.#",
    "#....#.x.#....#",
    "###############",
};

static struct {
    uint8_t map[LB_H][LB_W]; /* 0=empty, 1=wall, 2=flower, 3=skull, 4=heart, 5=gate_H, 6=gate_V */
    int8_t px, py;
    uint8_t dir, next_dir, lives, st, anim;
    uint16_t score, flowers_left;
    uint32_t last_ms;
    struct { int8_t x, y; uint8_t dir; uint16_t col; } bug[3];
} lb;

static void lb_reset_pos(void)
{
    lb.px = 7; lb.py = 11;
    lb.dir = 0u; lb.next_dir = 0u;
    lb.bug[0].x = 6; lb.bug[0].y = 7; lb.bug[0].dir = 2u; lb.bug[0].col = RGB(255, 190, 40);
    lb.bug[1].x = 7; lb.bug[1].y = 7; lb.bug[1].dir = 3u; lb.bug[1].col = RGB(80, 230, 255);
    lb.bug[2].x = 8; lb.bug[2].y = 7; lb.bug[2].dir = 0u; lb.bug[2].col = RGB(220, 90, 255);
}

static void lb_init_map(void)
{
    uint32_t r, c;
    lb.flowers_left = 0u;
    for (r = 0u; r < LB_H; r++) {
        for (c = 0u; c < LB_W; c++) {
            char ch = LB_MAP[r][c];
            if (ch == '#')      lb.map[r][c] = 1u;
            else if (ch == '.') { lb.map[r][c] = 2u; lb.flowers_left++; }
            else if (ch == 'x') lb.map[r][c] = 3u;
            else if (ch == 'H') { lb.map[r][c] = 4u; lb.flowers_left++; }
            else if (ch == 'G') lb.map[r][c] = 5u;
            else if (ch == 'V') lb.map[r][c] = 6u;
            else                lb.map[r][c] = 0u;
        }
    }
}

static void lb_draw(void)
{
    uint32_t strip, r, c, i;
    char h1[12] = "SCR 0000", h2[12] = "L3  HI 0000";
    fmt_num(h1 + 4, lb.score, 4u);
    h2[1] = (char)('0' + (lb.lives % 10u));
    fmt_num(h2 + 7, save_data.hi_ladybug > 9999u ? 9999u : save_data.hi_ladybug, 4u);

    for (strip = 0u; strip < 2u; strip++) {
        int32_t y_off = (int32_t)(strip * 120u);
        cv_begin(240, 120, RGB(12, 16, 12));

        if (strip == 0u) {
            cv_rect(0, 0, 240, 24, C_BLACK);
            cv_text(6, 4, &FONT_S, h1, RGB(255, 95, 115));
            cv_text(132, 4, &FONT_S, h2, RGB(255, 215, 70));
        }

        for (r = 0u; r < LB_H; r++) {
            int32_t py = LB_BY + (int32_t)r * LB_CELL - y_off;
            if (py + LB_CELL <= 0 || py >= 120) continue;
            for (c = 0u; c < LB_W; c++) {
                int32_t px = LB_BX + (int32_t)c * LB_CELL;
                uint8_t cell = lb.map[r][c];
                if (cell == 1u) {
                    cv_rect(px + 1, py + 1, 12, 12, RGB(40, 120, 210));
                } else if (cell == 2u) {
                    cv_rect(px + 5, py + 5, 4, 4, RGB(255, 235, 90));
                } else if (cell == 3u) {
                    /* Skull danger */
                    cv_rect(px + 3, py + 2, 8, 8, RGB(240, 55, 55));
                    cv_rect(px + 4, py + 4, 2, 2, C_BLACK);
                    cv_rect(px + 8, py + 4, 2, 2, C_BLACK);
                } else if (cell == 4u) {
                    /* Bonus heart */
                    cv_rect(px + 3, py + 3, 8, 7, RGB(255, 80, 170));
                } else if (cell == 5u) {
                    /* Horizontal turnstile door */
                    cv_rect(px, py + 5, 14, 4, RGB(70, 235, 100));
                } else if (cell == 6u) {
                    /* Vertical turnstile door */
                    cv_rect(px + 5, py, 4, 14, RGB(70, 235, 100));
                }
            }
        }

        /* Lady Bug */
        {
            int32_t mx = LB_BX + (int32_t)lb.px * LB_CELL;
            int32_t my = LB_BY + (int32_t)lb.py * LB_CELL - y_off;
            if (my + LB_CELL > 0 && my < 120) {
                cv_rect(mx + 2, my + 2, 10, 10, RGB(235, 40, 50));
                cv_rect(mx + 4, my + 4, 2, 2, C_BLACK);
                cv_rect(mx + 8, my + 4, 2, 2, C_BLACK);
                cv_rect(mx + 6, my + 8, 2, 2, C_BLACK);
            }
        }

        /* Enemy bugs */
        for (i = 0u; i < 3u; i++) {
            int32_t bx = LB_BX + (int32_t)lb.bug[i].x * LB_CELL;
            int32_t by = LB_BY + (int32_t)lb.bug[i].y * LB_CELL - y_off;
            if (by + LB_CELL > 0 && by < 120) {
                cv_rect(bx + 2, by + 2, 10, 10, lb.bug[i].col);
                cv_rect(bx + 4, by + 3, 2, 2, C_BLACK);
                cv_rect(bx + 8, by + 3, 2, 2, C_BLACK);
            }
        }
        cv_blit(0, y_off);
    }
}

static int lb_can_pass(int8_t x, int8_t y, uint8_t d, uint8_t is_player)
{
    uint8_t cell;
    if (x < 0 || x >= (int8_t)LB_W || y < 0 || y >= (int8_t)LB_H) return 0;
    cell = lb.map[y][x];
    if (cell == 1u) return 0;
    if (!is_player && cell == 3u) return 0; /* bugs avoid skulls */
    /* Gate blocks movement perpendicular to its bar for enemies, but Lady Bug flips it! */
    if (!is_player) {
        if (cell == 5u && (d == 1u || d == 3u)) return 0;
        if (cell == 6u && (d == 0u || d == 2u)) return 0;
    }
    return 1;
}

static void lb_die(void)
{
    sfx_crash();
    if (lb.lives > 1u) {
        lb.lives--;
        lb_reset_pos();
    } else {
        lb.lives = 0u;
        lb.st = LB_OVER;
        fm1_led_key(BTN_PLAY, 0);
        sfx_gameover();
        lb_draw();
        lcd_fill(20, 84, 200, 82, C_BLACK);
        draw_text_box(24, 90, 192, &FONT_L, "GAME OVER", RGB(255, 90, 90), 1);
        draw_text_box(24, 134, 192, &FONT_S, "PLAY: RETRY  HOME: MENU", C_WHITE, 1);
    }
}

static void lb_start(void)
{
    lb.score = 0u; lb.lives = 3u; lb.anim = 0u;
    lb.st = LB_PLAY; lb.last_ms = fm1_ms;
    lb_init_map();
    lb_reset_pos();
    fm1_led_key(BTN_PLAY, 1);
    sfx_start();
    lb_draw();
}

static void ladybug_enter(void)
{
    bgm_set(0u);
    lb.st = LB_TITLE;
    fm1_led_key(BTN_PLAY, 0);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(16, 38, 208, &FONT_L, "LADY BUG", RGB(255, 80, 95), 1);
    draw_text_box(16, 86, 208, &FONT_S, "C / C#-D# / D / E: MOVE", C_WHITE, 1);
    draw_text_box(16, 108, 208, &FONT_S, "GREEN DOORS FLIP 90 DEG!", RGB(80, 235, 110), 1);
    draw_text_box(16, 130, 208, &FONT_S, "AVOID RED SKULLS & BUGS", RGB(255, 120, 120), 1);
    draw_text_box(16, 184, 208, &FONT_S, "PRESS PLAY TO START", RGB(255, 215, 70), 1);
}

static int ladybug_tick(uint32_t down_btns, uint32_t down_keys, int32_t enc_turn)
{
    if (down_btns & (1u << BTN_HOME)) { fm1_led_key(BTN_PLAY, 0); return 1; }
    if (lb.st == LB_TITLE || lb.st == LB_OVER) {
        if ((down_btns & (1u << BTN_PLAY)) || down_keys) lb_start();
        return 0;
    }
    if (down_btns & (1u << BTN_PLAY)) {
        if (lb.st == LB_PLAY) {
            lb.st = LB_PAUSE;
            fm1_led_key(BTN_PLAY, 0);
            draw_text_box(50, 104, 140, &FONT_L, "PAUSE", RGB(255, 215, 70), 1);
        } else {
            lb.st = LB_PLAY;
            fm1_led_key(BTN_PLAY, 1);
            lb.last_ms = fm1_ms;
        }
    }
    if (lb.st != LB_PLAY) return 0;

    if (enc_turn > 0) lb.next_dir = (uint8_t)((lb.dir + 1u) & 3u);
    else if (enc_turn < 0) lb.next_dir = (uint8_t)((lb.dir + 3u) & 3u);
    if ((down_keys & MASK_KEY_E) || (down_btns & (1u << BTN_OCT_UP)))   lb.next_dir = 0u;
    if ((down_keys & MASK_KEY_D) || (down_btns & (1u << BTN_SEL)))      lb.next_dir = 1u;
    if ((down_keys & MASK_KEY_C) || (down_btns & (1u << BTN_OCT_DOWN))) lb.next_dir = 2u;
    if ((down_keys & MASK_KEY_UP) || (down_btns & (1u << BTN_ENV)))     lb.next_dir = 3u;

    if ((uint32_t)(fm1_ms - lb.last_ms) >= 155u) {
        static const int8_t DX[4] = {1, 0, -1, 0};
        static const int8_t DY[4] = {0, 1, 0, -1};
        uint32_t i;
        uint8_t cell;
        lb.last_ms = fm1_ms;
        lb.anim++;

        if (lb_can_pass((int8_t)(lb.px + DX[lb.next_dir]), (int8_t)(lb.py + DY[lb.next_dir]), lb.next_dir, 1u)) {
            lb.dir = lb.next_dir;
        }
        if (lb_can_pass((int8_t)(lb.px + DX[lb.dir]), (int8_t)(lb.py + DY[lb.dir]), lb.dir, 1u)) {
            lb.px = (int8_t)(lb.px + DX[lb.dir]);
            lb.py = (int8_t)(lb.py + DY[lb.dir]);
        }

        cell = lb.map[lb.py][lb.px];
        if (cell == 2u) {
            lb.map[lb.py][lb.px] = 0u;
            lb.flowers_left--;
            lb.score += 10u;
            sfx_blip(78u, 14u);
        } else if (cell == 4u) {
            lb.map[lb.py][lb.px] = 0u;
            lb.flowers_left--;
            lb.score += 50u;
            sfx_eat();
        } else if (cell == 5u || cell == 6u) {
            /* Flip rotating door 90 degrees! */
            lb.map[lb.py][lb.px] = (cell == 5u) ? 6u : 5u;
            sfx_turn();
        } else if (cell == 3u) {
            lb_die();
            return 0;
        }

        if (lb.score > save_data.hi_ladybug) { save_data.hi_ladybug = lb.score; save_scores(); }
        if (lb.flowers_left == 0u) {
            lb.score += 200u;
            lb_init_map();
            lb_reset_pos();
            sfx_line();
        }

        /* Move enemy bugs */
        for (i = 0u; i < 3u; i++) {
            uint8_t d, valid[4], vn = 0u;
            uint8_t rev = (uint8_t)((lb.bug[i].dir + 2u) & 3u);
            if (lb.bug[i].x == lb.px && lb.bug[i].y == lb.py) { lb_die(); return 0; }
            for (d = 0u; d < 4u; d++) {
                if (d != rev && lb_can_pass((int8_t)(lb.bug[i].x + DX[d]), (int8_t)(lb.bug[i].y + DY[d]), d, 0u)) {
                    valid[vn++] = d;
                }
            }
            if (vn == 0u && lb_can_pass((int8_t)(lb.bug[i].x + DX[rev]), (int8_t)(lb.bug[i].y + DY[rev]), rev, 0u)) {
                valid[vn++] = rev;
            }
            if (vn > 0u) {
                lb.bug[i].dir = valid[arcade_rand() % vn];
                lb.bug[i].x = (int8_t)(lb.bug[i].x + DX[lb.bug[i].dir]);
                lb.bug[i].y = (int8_t)(lb.bug[i].y + DY[lb.bug[i].dir]);
            }
            if (lb.bug[i].x == lb.px && lb.bug[i].y == lb.py) { lb_die(); return 0; }
        }
        lb_draw();
    }
    return 0;
}
