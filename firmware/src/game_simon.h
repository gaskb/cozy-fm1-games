/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_common.h"
#include "arcade_audio.h"

/* SYNTH SIMON: Audio-visual FM memory game driven by the FM-1's physical key LEDs.
 * CLASSIC (4 keys): C4, E4, G4, C5 (true musical pitches, dim glow landmarks, bright LED flash)
 * MAESTRO (7 keys): C4..B4 white scale
 */

enum {
    SIM_TITLE   = 0,
    SIM_SHOW_ON = 1,
    SIM_SHOW_GAP= 2,
    SIM_INPUT   = 3,
    SIM_NICE    = 4,
    SIM_OVER    = 5
};

#define SIM_MAX_SEQ 64u

/* Key indices (0 = F3 -> MIDI 53) */
static const uint8_t SIM_KEYS_4[4]  = { 7u, 11u, 14u, 19u };          /* C4, E4, G4, C5 */
static const uint8_t SIM_MIDI_4[4]  = { 60u, 64u, 67u, 72u };
static const char *const SIM_LBL_4[4] = { "C4", "E4", "G4", "C5" };

static const uint8_t SIM_KEYS_7[7]  = { 7u, 9u, 11u, 12u, 14u, 16u, 18u }; /* C4..B4 */
static const uint8_t SIM_MIDI_7[7]  = { 60u, 62u, 64u, 65u, 67u, 69u, 71u };
static const char *const SIM_LBL_7[7] = { "C", "D", "E", "F", "G", "A", "B" };

static const uint16_t SIM_DIM_COLS[7] = {
    RGB(120, 32, 38),  /* red */
    RGB(130, 72, 24),  /* orange */
    RGB(128, 112, 24), /* gold */
    RGB(30, 116, 52),  /* green */
    RGB(26, 98, 130),  /* cyan */
    RGB(46, 62, 148),  /* blue */
    RGB(110, 42, 134)  /* violet */
};

static const uint16_t SIM_LIT_COLS[7] = {
    RGB(255, 85, 95),
    RGB(255, 165, 60),
    RGB(255, 235, 75),
    RGB(90, 255, 135),
    RGB(75, 235, 255),
    RGB(125, 165, 255),
    RGB(235, 115, 255)
};

static const uint8_t SIM_4_COL_IDX[4] = { 0u, 3u, 5u, 2u }; /* Red, Green, Blue, Gold */

static struct {
    uint8_t st, maestro;
    uint8_t seq[SIM_MAX_SEQ];
    uint8_t seq_len, show_idx, inp_idx;
    int8_t  lit_pad;     /* -1 = none, 0..n-1 = currently lit */
    uint8_t wrong_pad;
    uint16_t score;
    uint32_t phase_ms, flash_until_ms;
} sim;

static uint8_t sim_nkeys(void) { return sim.maestro ? 7u : 4u; }
static uint8_t sim_key_id(uint8_t pad) { return sim.maestro ? SIM_KEYS_7[pad] : SIM_KEYS_4[pad]; }
static uint8_t sim_midi(uint8_t pad)   { return sim.maestro ? SIM_MIDI_7[pad] : SIM_MIDI_4[pad]; }

/* Light active keys with dim glow as landmarks, and brighten the active pad's LED */
static void sim_sync_leds(int8_t lit)
{
    uint32_t i;
    uint8_t n = sim_nkeys();
    for (i = 0u; i < 27u; i++) {
        fm1_led_key(KEY_LED(i), 0);
        fm1_led_key_glow(KEY_LED(i), 0);
    }
    for (i = 0u; i < n; i++) {
        uint32_t kid = KEY_LED(sim_key_id((uint8_t)i));
        fm1_led_key_glow(kid, 1);
        if ((int8_t)i == lit) fm1_led_key(kid, 1);
    }
}

static uint32_t sim_step_ms(void)
{
    uint32_t ms = 420u;
    if (sim.seq_len > 2u) {
        uint32_t dec = (uint32_t)(sim.seq_len - 2u) * 20u;
        ms = (dec < 210u) ? (ms - dec) : 210u;
    }
    return ms;
}

static void sim_draw_board(void)
{
    uint32_t strip;
    const char *status =
        (sim.st == SIM_SHOW_ON || sim.st == SIM_SHOW_GAP) ? "WATCH & LISTEN" :
        (sim.st == SIM_INPUT) ? "YOUR TURN!" :
        (sim.st == SIM_NICE)  ? "NICE!" : "GAME OVER";
    uint16_t st_col =
        (sim.st == SIM_INPUT) ? RGB(110, 255, 140) :
        (sim.st == SIM_NICE)  ? RGB(255, 225, 75) :
        (sim.st == SIM_OVER)  ? RGB(255, 90, 90) : RGB(120, 210, 255);

    for (strip = 0u; strip < 2u; strip++) {
        int32_t sy = (int32_t)(strip * 120u);
        uint16_t bg = RGB(9, 12, 20);
        cv_begin(240, 120, bg);

        if (strip == 0u) {
            char h1[14] = "RND 00";
            char h2[18] = "SCR 00000";
            char h3[10] = "HI 00000";
            fmt_num(h1 + 4, sim.seq_len, 2u);
            fmt_num(h2 + 4, sim.score, ARCADE_SCORE_DIGITS);
            fmt_num(h3 + 3, save_data.hi[GID_SIMON], ARCADE_SCORE_DIGITS);

            cv_rect(0, 0, 240, 22, RGB(14, 18, 30));
            cv_text_bg(6, 3, &FONT_S, h1, RGB(120, 245, 255), RGB(14, 18, 30));
            cv_text_bg(76, 3, &FONT_S, h2, C_WHITE, RGB(14, 18, 30));
            cv_text_bg(234 - text_w(&FONT_S, h3), 3, &FONT_S, h3, RGB(255, 215, 70), RGB(14, 18, 30));
            {
                int32_t sw = text_w(&FONT_S, status);
                cv_text_bg((240 - sw) / 2, 26, &FONT_S, status, st_col, bg);
            }
        }

        if (!sim.maestro) {
            /* 4 large classic quadrant pads (y = 48..204) */
            static const int16_t PX[4] = { 12, 126, 12, 126 };
            static const int16_t PY[4] = { 48, 48, 128, 128 };
            uint8_t p;
            for (p = 0u; p < 4u; p++) {
                int32_t x = PX[p];
                int32_t y = PY[p] - sy;
                uint8_t ci = SIM_4_COL_IDX[p];
                int is_lit = (sim.lit_pad == (int8_t)p);
                uint16_t fill = is_lit ? SIM_LIT_COLS[ci] : SIM_DIM_COLS[ci];
                uint16_t brd  = is_lit ? C_WHITE : RGB(45, 55, 75);
                if (y + 72 <= 0 || y >= 120) continue;
                cv_rect(x, y, 102, 72, brd);
                cv_rect(x + 3, y + 3, 96, 66, fill);
                {
                    int32_t lw = text_w(&FONT_L, SIM_LBL_4[p]);
                    cv_text_bg(x + (102 - lw) / 2, y + 20, &FONT_L, SIM_LBL_4[p],
                               is_lit ? RGB(10, 12, 18) : C_WHITE, fill);
                }
            }
        } else {
            /* 7 vertical synth-key bars (y = 50..202) */
            uint8_t p;
            for (p = 0u; p < 7u; p++) {
                int32_t x = 6 + (int32_t)p * 33;
                int32_t y = 50 - sy;
                int is_lit = (sim.lit_pad == (int8_t)p);
                uint16_t fill = is_lit ? SIM_LIT_COLS[p] : SIM_DIM_COLS[p];
                uint16_t brd  = is_lit ? C_WHITE : RGB(45, 55, 75);
                cv_rect(x, y, 30, 152, brd);
                cv_rect(x + 2, y + 2, 26, 148, fill);
                if (strip == 1u) {
                    int32_t lw = text_w(&FONT_S, SIM_LBL_7[p]);
                    cv_text_bg(x + (30 - lw) / 2, 178 - sy, &FONT_S, SIM_LBL_7[p],
                               is_lit ? RGB(10, 12, 18) : C_WHITE, fill);
                }
            }
        }

        /* Bottom progress bar (y = 212..234 -> local 92..114) */
        if (strip == 1u) {
            uint8_t done = (sim.st == SIM_INPUT) ? sim.inp_idx :
                           (sim.st == SIM_NICE)  ? sim.seq_len : sim.show_idx;
            int32_t bar_w = 216;
            int32_t fill_w = (sim.seq_len > 0u) ? (int32_t)((uint32_t)done * (uint32_t)bar_w / (uint32_t)sim.seq_len) : 0;
            cv_rect(12, 90, bar_w, 8, RGB(24, 30, 44));
            if (fill_w > 0) cv_rect(12, 90, fill_w, 8, RGB(110, 245, 160));
            if (sim.st == SIM_OVER) {
                const char *msg = UI_RETRY_HINT;
                int32_t mw = text_w(&FONT_S, msg);
                cv_text_bg((240 - mw) / 2, 101, &FONT_S, msg, C_WHITE, bg);
            } else {
                const char *msg = sim.maestro ? "KEYS C4..B4 (LED GUIDED)" : "KEYS C4 E4 G4 C5 (LEDs)";
                int32_t mw = text_w(&FONT_S, msg);
                cv_text_bg((240 - mw) / 2, 101, &FONT_S, msg, RGB(140, 158, 182), bg);
            }
        }

        cv_blit(0, (uint32_t)sy);
    }
    lcd_sync();
}

static void sim_draw_title(void)
{
    const char *m = sim.maestro ? "MODE: MAESTRO (7 KEYS)" : "MODE: CLASSIC (4 KEYS)";
    bgm_set(0u);
    fm1_led_key(BTN_PLAY, 0);
    sim_sync_leds(-1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(12, 22, 216, &FONT_L, "SYNTH SIMON", RGB(120, 245, 255), 1);
    draw_text_box(12, 64, 216, &FONT_S, m, RGB(110, 255, 140), 1);
    draw_text_box(12, 86, 216, &FONT_S, "(" UI_KNOB1_LBL " / OCT TO SWITCH)", RGB(130, 145, 170), 1);
    draw_text_box(12, 118, 216, &FONT_S, "FOLLOW THE FM NOTES", C_WHITE, 1);
    draw_text_box(12, 140, 216, &FONT_S, UI_SIMON_VISUAL, RGB(255, 220, 75), 1);
    draw_text_box(12, 166, 216, &FONT_S, UI_BACK_HINT, RGB(130, 140, 160), 1);
    draw_text_box(12, 194, 216, &FONT_S, "PRESS PLAY TO START", RGB(255, 130, 225), 1);
}

static void sim_begin_playback(void)
{
    sim.show_idx = 0u;
    sim.inp_idx = 0u;
    sim.lit_pad = (int8_t)sim.seq[0];
    sim.st = SIM_SHOW_ON;
    sim.phase_ms = fm1_ms;
    sim_sync_leds(sim.lit_pad);
    sfx_tone(sim_midi((uint8_t)sim.lit_pad), (uint16_t)sim_step_ms());
    sim_draw_board();
}

static void sim_start(void)
{
    sim.score = 0u;
    sim.seq_len = 1u;
    sim.seq[0] = (uint8_t)(arcade_rand() % sim_nkeys());
    sim.lit_pad = -1;
    fm1_led_key(BTN_PLAY, 1);
    sim_begin_playback();
}

static void simon_enter(void)
{
    sim.st = SIM_TITLE;
    sim.maestro = 0u;
    sim_draw_title();
}

static int simon_tick(const arcade_input_t *in)
{
    uint32_t down_btns = in->down_btns, down_keys = in->down_keys;

    if (down_btns & (1u << BTN_HOME)) {
        fm1_led_key(BTN_PLAY, 0);
        arcade_clear_glow();
        return 1;
    }

    if (sim.st == SIM_TITLE) {
        if (in->turn != 0 || (down_btns & ((1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP)))) {
            sim.maestro ^= 1u;
            sfx_turn();
            sim_draw_title();
        } else if (down_btns & ((1u << BTN_PLAY) | (1u << BTN_REC))) {
            sim_start();
        }
        return 0;
    }

    if (sim.st == SIM_OVER) {
        if (down_btns & ((1u << BTN_PLAY) | (1u << BTN_REC))) {
            sim_start();
        }
        return 0;
    }

    if (sim.st == SIM_SHOW_ON) {
        if ((uint32_t)(fm1_ms - sim.phase_ms) >= sim_step_ms()) {
            sim.lit_pad = -1;
            sim.st = SIM_SHOW_GAP;
            sim.phase_ms = fm1_ms;
            sim_sync_leds(-1);
            sim_draw_board();
        }
        return 0;
    }

    if (sim.st == SIM_SHOW_GAP) {
        uint32_t gap = sim_step_ms() / 3u;
        if (gap < 90u) gap = 90u;
        if ((uint32_t)(fm1_ms - sim.phase_ms) >= gap) {
            sim.show_idx++;
            if (sim.show_idx >= sim.seq_len) {
                sim.st = SIM_INPUT;
                sim.inp_idx = 0u;
                sim.lit_pad = -1;
                sim.flash_until_ms = 0u;
                sim_sync_leds(-1);
                sim_draw_board();
            } else {
                sim.lit_pad = (int8_t)sim.seq[sim.show_idx];
                sim.st = SIM_SHOW_ON;
                sim.phase_ms = fm1_ms;
                sim_sync_leds(sim.lit_pad);
                sfx_tone(sim_midi((uint8_t)sim.lit_pad), (uint16_t)sim_step_ms());
                sim_draw_board();
            }
        }
        return 0;
    }

    if (sim.st == SIM_NICE) {
        if ((uint32_t)(fm1_ms - sim.phase_ms) >= 650u) {
            if (sim.seq_len < SIM_MAX_SEQ) {
                sim.seq[sim.seq_len++] = (uint8_t)(arcade_rand() % sim_nkeys());
            }
            sim_begin_playback();
        }
        return 0;
    }

    /* SIM_INPUT: turn off player's momentary pad flash once expired */
    if (sim.lit_pad >= 0 && sim.flash_until_ms != 0u && (int32_t)(fm1_ms - sim.flash_until_ms) >= 0) {
        sim.lit_pad = -1;
        sim.flash_until_ms = 0u;
        sim_sync_leds(-1);
        sim_draw_board();
    }

    /* Check pressed active piano keys */
    if (down_keys) {
        uint8_t i, n = sim_nkeys();
        for (i = 0u; i < n; i++) {
            uint8_t k = sim_key_id(i);
            if ((down_keys >> k) & 1u) {
                if (i == sim.seq[sim.inp_idx]) {
                    /* Correct note! */
                    sim.lit_pad = (int8_t)i;
                    sim.flash_until_ms = fm1_ms + 220u;
                    sim_sync_leds(sim.lit_pad);
                    sfx_tone(sim_midi(i), 200u);
                    sim.inp_idx++;
                    if (sim.inp_idx >= sim.seq_len) {
                        uint16_t pts = (uint16_t)(sim.seq_len * (sim.maestro ? 15u : 10u));
                        sim.score = arcade_score_add(sim.score, pts);
                        arcade_record_hi(GID_SIMON, sim.score);
                        sim.st = SIM_NICE;
                        sim.phase_ms = fm1_ms;
                        sim_draw_board();
                    } else {
                        sim_draw_board();
                    }
                } else {
                    /* Wrong note: highlight the expected pad & LED */
                    sim.st = SIM_OVER;
                    sim.lit_pad = (int8_t)sim.seq[sim.inp_idx];
                    fm1_led_key(BTN_PLAY, 0);
                    sim_sync_leds(sim.lit_pad);
                    sfx_gameover();
                    arcade_save_when_silent();
                    sim_draw_board();
                }
                break;
            }
        }
    }
    return 0;
}
