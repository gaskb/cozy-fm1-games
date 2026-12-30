/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

enum { OR_TITLE = 0, OR_PLAY = 1, OR_PAUSE = 2, OR_OVER = 3 };

#define OR_CP_FIRST   (600u * 128u)
#define OR_CP_STEP    (500u * 128u)
#define OR_NUM_PHASES 4u

typedef struct {
    uint16_t sky[4];
    uint16_t sun;
    int16_t  sun_y;
    uint16_t mtn;
    uint16_t grass_a;
    uint16_t grass_b;
    uint16_t grass_tex;
    uint16_t palm_a;
    uint16_t palm_b;
} or_biome_t;

/* Four original atmospheric stages interpolated smoothly across checkpoints:
 * 0 Coastal Afternoon -> 1 Golden Sunset -> 2 Synthwave Dusk -> 3 Desert Dawn -> (cycles) */
static const or_biome_t OR_BIOMES[OR_NUM_PHASES] = {
    { /* 0: Coastal Afternoon */
        { RGB(22, 96, 196), RGB(48, 138, 224), RGB(98, 182, 238), RGB(164, 218, 244) },
        RGB(255, 244, 150), 34, RGB(46, 86, 136),
        RGB(26, 162, 58), RGB(18, 132, 44), RGB(44, 188, 72),
        RGB(28, 170, 62), RGB(48, 212, 82)
    },
    { /* 1: Golden Sunset */
        { RGB(20, 12, 55), RGB(65, 25, 95), RGB(150, 45, 90), RGB(230, 105, 55) },
        RGB(255, 210, 60), 54, RGB(35, 18, 52),
        RGB(142, 126, 42), RGB(114, 96, 32), RGB(178, 148, 54),
        RGB(92, 118, 42), RGB(132, 156, 52)
    },
    { /* 2: Synthwave Dusk */
        { RGB(10, 8, 28), RGB(28, 14, 62), RGB(76, 22, 94), RGB(145, 36, 110) },
        RGB(255, 92, 120), 76, RGB(22, 10, 38),
        RGB(28, 26, 68), RGB(20, 18, 52), RGB(56, 38, 108),
        RGB(22, 58, 76), RGB(36, 92, 112)
    },
    { /* 3: Desert Dawn */
        { RGB(34, 42, 96), RGB(98, 66, 128), RGB(194, 102, 116), RGB(248, 172, 112) },
        RGB(255, 228, 120), 52, RGB(72, 46, 78),
        RGB(168, 144, 92), RGB(140, 118, 72), RGB(196, 172, 114),
        RGB(78, 142, 74), RGB(108, 178, 92)
    }
};

#define OR_ROAD_A  RGB(55, 58, 66)
#define OR_ROAD_B  RGB(48, 50, 58)
#define OR_CURB_R  RGB(230, 45, 45)
#define OR_CURB_W  RGB(240, 240, 240)
#define OR_LANE    RGB(235, 235, 210)

#define OR_NCARS 1u

static struct {
    int32_t speed;      /* 0..280 (scaled *1 for km/h) */
    int32_t player_x;   /* -140..140 (0 = center of road) */
    int32_t steer_vis;  /* -1, 0, +1 for car tilt */
    int32_t sky_x;      /* horizon parallax */
    uint32_t pos;       /* road Z position */
    int32_t curve;      /* current road curve (-80..80) */
    int32_t target_curve;
    uint32_t seg_rem;   /* distance until next curve change */
    uint32_t next_cp;   /* next checkpoint in road units (wrap-safe) */
    uint32_t cp_start_pos;
    uint16_t cp_count;
    uint16_t time_s;
    uint16_t score;
    uint8_t st, bgm_mode, new_hi, crash_t, cp_flash;
    uint32_t last_frame_ms, last_sec_ms;

    struct {
        uint32_t z;     /* 100..2000 (0 = closest) */
        int8_t lane;    /* -1, 0, +1 */
        uint8_t col_idx;
    } cars[OR_NCARS];
} orun;

static uint16_t or_lerp_rgb565(uint16_t a, uint16_t b, uint32_t t)
{
    uint32_t it = 256u - t;
    uint32_t ar = (a >> 11) & 31u, ag = (a >> 5) & 63u, ab = a & 31u;
    uint32_t br = (b >> 11) & 31u, bg = (b >> 5) & 63u, bb = b & 31u;
    uint32_t r = (ar * it + br * t + 128u) >> 8;
    uint32_t g = (ag * it + bg * t + 128u) >> 8;
    uint32_t bl = (ab * it + bb * t + 128u) >> 8;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

static void or_eval_scenery(or_biome_t *out)
{
    uint32_t span = orun.next_cp - orun.cp_start_pos;
    uint32_t prog = orun.pos - orun.cp_start_pos;
    uint32_t t = (span == 0u || prog >= span) ? 255u : ((prog * 256u) / span);
    const or_biome_t *a = &OR_BIOMES[orun.cp_count % OR_NUM_PHASES];
    const or_biome_t *b = &OR_BIOMES[(orun.cp_count + 1u) % OR_NUM_PHASES];
    uint32_t i;

    for (i = 0u; i < 4u; i++) out->sky[i] = or_lerp_rgb565(a->sky[i], b->sky[i], t);
    out->sun = or_lerp_rgb565(a->sun, b->sun, t);
    out->sun_y = (int16_t)(a->sun_y + (((int32_t)(b->sun_y - a->sun_y) * (int32_t)t) >> 8));
    out->mtn = or_lerp_rgb565(a->mtn, b->mtn, t);
    out->grass_a = or_lerp_rgb565(a->grass_a, b->grass_a, t);
    out->grass_b = or_lerp_rgb565(a->grass_b, b->grass_b, t);
    out->grass_tex = or_lerp_rgb565(a->grass_tex, b->grass_tex, t);
    out->palm_a = or_lerp_rgb565(a->palm_a, b->palm_a, t);
    out->palm_b = or_lerp_rgb565(a->palm_b, b->palm_b, t);
}

static const uint16_t OR_CAR_COLS[3] = {
    RGB(60, 150, 255),
    RGB(255, 215, 50),
    RGB(220, 230, 240)
};

static void or_draw_top(void)
{
    or_biome_t sc;
    int32_t sx, sy;
    char hud1[17] = "TIME 45  KMH 000";
    char hud2[14] = "SCR 00000", hi[10] = "HI 00000";
    const char *trk = (orun.bgm_mode == 2u) ? "MAGICAL" :
                      (orun.bgm_mode == 3u) ? "BREEZE" :
                      (orun.bgm_mode == 4u) ? "SPLASH" : "BGM OFF";

    or_eval_scenery(&sc);
    cv_begin(240, 120, sc.sky[0]);
    cv_rect(0, 30, 240, 30, sc.sky[1]);
    cv_rect(0, 60, 240, 30, sc.sky[2]);
    cv_rect(0, 90, 240, 30, sc.sky[3]);

    /* Retro sun descending smoothly toward the horizon across checkpoints */
    sx = 120 + ((orun.sky_x >> 2) % 240);
    if (sx < -40) sx += 240;
    if (sx > 280) sx -= 240;
    sy = (int32_t)sc.sun_y;
    cv_rect(sx - 24, sy, 48, 36, sc.sun);
    cv_rect(sx - 28, sy + 8, 56, 28, sc.sun);
    cv_rect(sx - 28, sy + 20, 56, 2, sc.sky[2]);
    cv_rect(sx - 28, sy + 26, 56, 3, sc.sky[2]);
    cv_rect(sx - 28, sy + 32, 56, 4, sc.sky[3]);

    /* Distant mountain silhouette */
    {
        int32_t i, off = orun.sky_x;
        for (i = -2; i < 8; i++) {
            int32_t mx = ((i * 48 + off) % 336) - 48;
            cv_rect(mx, 102, 36, 18, sc.mtn);
            cv_rect(mx + 8, 94, 20, 8, sc.mtn);
            cv_rect(mx + 14, 88, 8, 6, sc.mtn);
        }
    }

    /* HUD */
    fmt_num(hud1 + 5, orun.time_s, 2u);
    hud1[7] = ' ';
    fmt_num(hud1 + 13, (uint16_t)orun.speed, 3u);
    fmt_num(hud2 + 4, orun.score, ARCADE_SCORE_DIGITS);
    cv_text(6, 4, &FONT_S, hud1, C_WHITE);
    fmt_num(hi + 3, save_data.hi[GID_OUTRUN], ARCADE_SCORE_DIGITS);
    cv_text(6, 22, &FONT_S, hud2, RGB(255, 215, 70));
    cv_text(94, 22, &FONT_S, hi, RGB(255, 215, 70));
    cv_text(234 - text_w(&FONT_S, trk), 22, &FONT_S, trk, RGB(180, 230, 255));

    if (orun.cp_flash > 0u) {
        cv_text(52, 52, &FONT_L, "CHECKPOINT!", RGB(120, 255, 140));
    }
    cv_blit(0, 0);
}

static void or_draw_palm(int32_t x, int32_t y, int32_t h, uint16_t col_a, uint16_t col_b)
{
    int32_t w = h / 6;
    if (w < 2) w = 2;
    if (x < -20 || x > 260) return;
    /* Trunk */
    cv_rect(x - w / 2, y - h, w, h, RGB(120, 72, 35));
    /* Crown */
    cv_rect(x - h / 3, y - h - w, (h * 2) / 3, w * 2, col_a);
    cv_rect(x - h / 2, y - h, h, w, col_b);
}

static void or_draw_player_car(int32_t tilt)
{
    int32_t cx = 120 + tilt * 3;
    int32_t cy = 96;
    uint16_t body = (orun.crash_t & 2u) ? RGB(255, 255, 255) : RGB(225, 30, 35);
    /* Shadow */
    cv_rect(cx - 24, cy + 16, 48, 5, RGB(20, 20, 25));
    /* Tires */
    cv_rect(cx - 23, cy + 8, 8, 10, C_BLACK);
    cv_rect(cx + 15, cy + 8, 8, 10, C_BLACK);
    /* Body */
    cv_rect(cx - 20, cy + 3, 40, 11, body);
    cv_rect(cx - 14, cy - 3, 28, 7, RGB(185, 20, 25));
    /* Windshield & seats */
    cv_rect(cx - 11, cy - 2, 22, 4, RGB(90, 190, 240));
    cv_rect(cx - 8, cy - 5, 5, 3, RGB(255, 210, 160)); /* Driver */
    cv_rect(cx + 3, cy - 5, 5, 3, RGB(255, 230, 110)); /* Passenger */
    /* Twin tail-lights */
    cv_rect(cx - 17, cy + 6, 7, 3, RGB(255, 190, 60));
    cv_rect(cx + 10, cy + 6, 7, 3, RGB(255, 190, 60));
}

static void or_draw_road(void)
{
    or_biome_t sc;
    int32_t y;
    int32_t i;

    or_eval_scenery(&sc);
    cv_begin(240, 120, sc.grass_a);

    for (y = 0; y < 120; y++) {
        uint32_t z = 2400u / (uint32_t)(y + 6);
        uint32_t band = ((z + (orun.pos >> 3)) >> 4) & 1u;
        uint32_t tex = ((z + (orun.pos >> 3)) >> 3) & 3u;
        int32_t rw = 8 + (y * 96) / 119;
        int32_t inv_y = 119 - y;
        int32_t curve_dx = (orun.curve * inv_y * inv_y) >> 14;
        int32_t player_dx = (orun.player_x * y) / 119;
        int32_t cx = 120 + curve_dx - player_dx;
        int32_t cw = 2 + (y * 9) / 119;

        /* Evolving roadside grass stripe + procedural roadside texture accent */
        cv_rect(0, y, 240, 1, band ? sc.grass_a : sc.grass_b);
        if (tex == 0u && y > 10) {
            int32_t tw = 4 + (y >> 3);
            int32_t lx = cx - rw - cw - tw - 6;
            int32_t rx = cx + rw + cw + 6;
            if (lx > 0) cv_rect(lx, y, tw, 1, sc.grass_tex);
            if (rx < 240) cv_rect(rx, y, tw, 1, sc.grass_tex);
        }
        /* Curbs */
        cv_rect(cx - rw - cw, y, cw, 1, band ? OR_CURB_R : OR_CURB_W);
        cv_rect(cx + rw, y, cw, 1, band ? OR_CURB_R : OR_CURB_W);
        /* Asphalt */
        cv_rect(cx - rw, y, rw * 2, 1, band ? OR_ROAD_A : OR_ROAD_B);
        /* Lane dividers (3 lanes -> 2 dashed lines) */
        if (band) {
            int32_t lw = (y > 60) ? 2 : 1;
            cv_rect(cx - rw / 3, y, lw, 1, OR_LANE);
            cv_rect(cx + rw / 3, y, lw, 1, OR_LANE);
        }
    }

    /* Roadside palm trees (drawn back-to-front) */
    for (i = 3; i >= 0; i--) {
        uint32_t tz = (uint32_t)((3 - i) * 90 + 30) - ((orun.pos >> 3) % 90u);
        int32_t ty = (int32_t)(2400u / (tz + 15u)) - 6;
        if (ty > 4 && ty < 118) {
            int32_t rw = 8 + (ty * 96) / 119;
            int32_t inv_y = 119 - ty;
            int32_t curve_dx = (orun.curve * inv_y * inv_y) >> 14;
            int32_t player_dx = (orun.player_x * ty) / 119;
            int32_t cx = 120 + curve_dx - player_dx;
            int32_t h = 10 + (ty * 34) / 119;
            or_draw_palm(cx - rw - h / 2 - 4, ty, h, sc.palm_a, sc.palm_b);
            or_draw_palm(cx + rw + h / 2 + 4, ty, h, sc.palm_a, sc.palm_b);
        }
    }

    /* Traffic cars */
    for (i = 0; i < (int32_t)OR_NCARS; i++) {
        uint32_t cz = orun.cars[i].z;
        int32_t cy = (int32_t)(2400u / (cz + 15u)) - 6;
        if (cy > 4 && cy < 118) {
            int32_t rw = 8 + (cy * 96) / 119;
            int32_t inv_y = 119 - cy;
            int32_t curve_dx = (orun.curve * inv_y * inv_y) >> 14;
            int32_t player_dx = (orun.player_x * cy) / 119;
            int32_t cx = 120 + curve_dx - player_dx + (int32_t)orun.cars[i].lane * (rw * 2 / 3);
            int32_t w = 6 + (cy * 26) / 119;
            int32_t h = 4 + (cy * 16) / 119;
            cv_rect(cx - w / 2, cy - h, w, h, OR_CAR_COLS[orun.cars[i].col_idx]);
            cv_rect(cx - w / 3, cy - h + 1, (w * 2) / 3, h / 3 + 1, RGB(40, 50, 70));
            cv_rect(cx - w / 2 + 1, cy - 3, w / 4 + 1, 2, RGB(255, 50, 50));
            cv_rect(cx + w / 4, cy - 3, w / 4 + 1, 2, RGB(255, 50, 50));
        }
    }

    or_draw_player_car(orun.steer_vis);
    cv_blit(0, 120);
}

static void or_start(void)
{
    uint32_t i;
    orun.speed = 60;
    orun.player_x = 0;
    orun.steer_vis = 0;
    orun.sky_x = 0;
    orun.pos = 0u;
    orun.curve = 0;
    orun.target_curve = 0;
    orun.seg_rem = 180u;
    orun.next_cp = OR_CP_FIRST;
    orun.cp_start_pos = 0u;
    orun.cp_count = 0u;
    orun.time_s = 45u;
    orun.score = 0u;
    orun.new_hi = 0u;
    orun.crash_t = 0u;
    orun.cp_flash = 0u;
    orun.st = OR_PLAY;
    orun.last_frame_ms = fm1_ms;
    orun.last_sec_ms = fm1_ms;

    for (i = 0u; i < OR_NCARS; i++) {
        orun.cars[i].z = 120u + i * 110u;
        orun.cars[i].lane = (int8_t)((int32_t)(i % 3u) - 1);
        orun.cars[i].col_idx = (uint8_t)(i % 3u);
    }

    fm1_led_key(BTN_PLAY, 1);
    if (bgm_enabled != orun.bgm_mode) bgm_set(orun.bgm_mode);
    sfx_start();
    or_draw_top();
    or_draw_road();
}

static void or_gameover(void)
{
    orun.st = OR_OVER;
    bgm_set(0u);
    fm1_led_key(BTN_PLAY, 0);
    sfx_gameover();
    arcade_save_when_silent();
    arcade_draw_gameover_banner("TIME OVER", RGB(255, 90, 90), orun.score, orun.new_hi);
}

static void or_step(uint32_t keys_held, uint32_t btns_held, int32_t enc_turn)
{
    uint32_t i, previous_pos = orun.pos;
    int32_t gas = (keys_held & (MASK_KEY_UP | MASK_KEY_F)) || (btns_held & (1u << BTN_ENV));
    int32_t brake = (keys_held & MASK_KEY_D) || (btns_held & (1u << BTN_SEL));
    int32_t left = (keys_held & MASK_KEY_C) || (btns_held & (1u << BTN_OCT_DOWN));
    int32_t right = (keys_held & MASK_KEY_E) || (btns_held & (1u << BTN_OCT_UP));

    /* Speed & off-road drag */
    if (orun.crash_t > 0u) {
        orun.crash_t--;
        orun.speed -= 8;
    } else if (gas) {
        orun.speed += 5;
    } else if (brake) {
        orun.speed -= 10;
    } else {
        orun.speed -= 2;
    }

    if (orun.player_x < -98 || orun.player_x > 98) {
        if (orun.speed > 110) orun.speed -= 6;
    }
    if (orun.speed < 0) orun.speed = 0;
    if (orun.speed > 280) orun.speed = 280;

    /* Steering */
    orun.steer_vis = 0;
    if (enc_turn != 0) {
        orun.player_x += enc_turn * 10;
        orun.steer_vis = (enc_turn > 0) ? 1 : -1;
    }
    if (orun.speed > 0) {
        if (left)  { orun.player_x -= 6; orun.steer_vis = -1; }
        if (right) { orun.player_x += 6; orun.steer_vis = 1; }
        /* Centrifugal pull on curves */
        orun.player_x -= (orun.curve * orun.speed) >> 11;
    }
    if (orun.player_x < -145) orun.player_x = -145;
    if (orun.player_x > 145)  orun.player_x = 145;

    /* Advance road */
    orun.pos += (uint32_t)orun.speed;
    orun.sky_x -= (orun.curve * orun.speed) >> 11;

    /* Curve segments */
    if (orun.seg_rem <= (uint32_t)(orun.speed >> 4)) {
        int32_t r = (int32_t)(arcade_rand() % 5u) - 2; /* -2..+2 */
        orun.target_curve = r * 35;
        orun.seg_rem = 120u + (arcade_rand() % 180u);
    } else {
        orun.seg_rem -= (uint32_t)(orun.speed >> 4);
    }
    if (orun.curve < orun.target_curve) orun.curve += 2;
    else if (orun.curve > orun.target_curve) orun.curve -= 2;

    /* Distance score & checkpoints */
    orun.score = arcade_score_add(orun.score, ((previous_pos & 127u) + (uint32_t)orun.speed) >> 7);
    if (arcade_record_hi(GID_OUTRUN, orun.score)) orun.new_hi = 1u;
    if ((int32_t)(orun.pos - orun.next_cp) >= 0) {
        orun.cp_start_pos = orun.next_cp;
        orun.next_cp += OR_CP_STEP;
        orun.cp_count++;
        orun.time_s = (uint16_t)(orun.time_s + 15u);
        if (orun.time_s > 99u) orun.time_s = 99u;
        orun.cp_flash = 25u;
        sfx_check();
    }
    if (orun.cp_flash > 0u) orun.cp_flash--;

    /* Traffic cars */
    for (i = 0u; i < OR_NCARS; i++) {
        int32_t dz = (orun.speed - 95) >> 4;
        int32_t nz = (int32_t)orun.cars[i].z - dz;
        if (nz < 8) {
            orun.cars[i].z = 260u + (arcade_rand() % 140u);
            orun.cars[i].lane = (int8_t)((int32_t)(arcade_rand() % 3u) - 1);
            orun.cars[i].col_idx = (uint8_t)(arcade_rand() % 3u);
        } else if (nz > 420) {
            orun.cars[i].z = 400u;
        } else {
            orun.cars[i].z = (uint32_t)nz;
        }

        /* Collision near camera */
        if (orun.crash_t == 0u && orun.cars[i].z >= 10u && orun.cars[i].z <= 22u) {
            int32_t car_x = (int32_t)orun.cars[i].lane * 64;
            int32_t diff = orun.player_x - car_x;
            if (diff < 0) diff = -diff;
            if (diff < 34) {
                orun.crash_t = 14u;
                orun.speed = 40;
                orun.cars[i].z = 320u;
                sfx_crash();
            }
        }
    }

    /* Countdown timer */
    if ((uint32_t)(fm1_ms - orun.last_sec_ms) >= 1000u) {
        orun.last_sec_ms += 1000u;
        if (orun.time_s > 0u) orun.time_s--;
        if (orun.time_s == 0u) {
            or_draw_top();
            or_gameover();
            return;
        }
    }

    or_draw_top();
    or_draw_road();
}

static void or_draw_title(void)
{
    const char *trk = (orun.bgm_mode == 2u) ? "MAGICAL SOUND SHOWER" :
                      (orun.bgm_mode == 3u) ? "PASSING BREEZE" :
                      (orun.bgm_mode == 4u) ? "SPLASH WAVE" : "RADIO OFF";
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(12, 28, 216, &FONT_L, "OUTRUN", RGB(255, 70, 90), 1);
    draw_text_box(12, 68, 216, &FONT_S, trk, RGB(255, 215, 70), 1);
    draw_text_box(12, 102, 216, &FONT_S, "C#-D# / F: GAS   D: BRAKE", C_WHITE, 1);
    draw_text_box(12, 124, 216, &FONT_S, UI_KNOB1_LBL " / C-E: STEER", C_WHITE, 1);
    draw_text_box(12, 146, 216, &FONT_S, "FX: RADIO  " UI_MENU_HINT, RGB(160, 200, 255), 1);
    draw_text_box(12, 192, 216, &FONT_S, "PRESS PLAY TO DRIVE!", RGB(120, 255, 140), 1);
}

static void outrun_enter(void)
{
    orun.st = OR_TITLE;
    orun.bgm_mode = 2u; /* Magical Sound Shower by default */
    fm1_led_key(BTN_PLAY, 0);
    bgm_set(orun.bgm_mode);
    or_draw_title();
}

static int outrun_tick(const arcade_input_t *in)
{
    uint32_t down_btns = in->down_btns, down_keys = in->down_keys;
    uint32_t keys_held = in->held_keys, btns_held = in->held_btns;
    int32_t enc_turn = in->turn;
    if (down_btns & (1u << BTN_HOME)) {
        bgm_set(0u);
        fm1_led_key(BTN_PLAY, 0);
        return 1;
    }

    if (down_btns & (1u << BTN_FX)) {
        if (orun.bgm_mode == 2u) orun.bgm_mode = 3u;
        else if (orun.bgm_mode == 3u) orun.bgm_mode = 4u;
        else if (orun.bgm_mode == 4u) orun.bgm_mode = 0u;
        else orun.bgm_mode = 2u;
        if (orun.st == OR_TITLE) {
            bgm_set(orun.bgm_mode);
            or_draw_title();
        } else if (orun.st == OR_PLAY) {
            bgm_set(orun.bgm_mode);
        }
    }

    if (orun.st == OR_TITLE || orun.st == OR_OVER) {
        if ((down_btns & (1u << BTN_PLAY)) || down_keys) or_start();
        return 0;
    }

    if (down_btns & (1u << BTN_PLAY)) {
        if (orun.st == OR_PLAY) {
            orun.st = OR_PAUSE;
            bgm_set_paused(1u);
            fm1_led_key(BTN_PLAY, 0);
            arcade_draw_pause_banner();
        } else {
            orun.st = OR_PLAY;
            /* A new radio choice starts on resume; an unchanged choice keeps its clock. */
            if (bgm_enabled != orun.bgm_mode) bgm_set(orun.bgm_mode);
            else bgm_set_paused(0u);
            fm1_led_key(BTN_PLAY, 1);
            orun.last_frame_ms = fm1_ms;
            orun.last_sec_ms = fm1_ms;
        }
    }
    if (orun.st != OR_PLAY) return 0;

    if ((uint32_t)(fm1_ms - orun.last_frame_ms) >= 30u) {
        orun.last_frame_ms = fm1_ms;
        or_step(keys_held, btns_held, enc_turn);
    }
    return 0;
}
