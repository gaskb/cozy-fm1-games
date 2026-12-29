/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "arcade_prefs.h"

/* The settings page uses the same palette and two-strip renderer as the menu. */
enum {
    SET_MUSIC_ON, SET_MUSIC_LEVEL, SET_SFX_ON, SET_SFX_LEVEL, SET_ROTARY,
#if !BOARD_SMK37
    SET_LED,
#endif
    SET_DEFAULTS, SET_RECORDS, SET_ROWS
};
static const char *const SET_LABELS[SET_ROWS] = {
    "MUSIC", "MUSIC LEVEL", "SFX", "SFX LEVEL", "ROTARY INPUT",
#if !BOARD_SMK37
    "LED LEVEL",
#endif
    "RESET DEFAULTS", "CLEAR RECORDS"
};
static uint8_t settings_row, settings_confirm, settings_yes;
static const char *settings_notice;

static const char *settings_value(uint8_t row, char *buf)
{
    static const char *const ROTARY_NAMES[] = { "BOTH", "KNOB1", "SELECT" };
    uint16_t percent;
    uint8_t digits;
    switch (row) {
    case SET_MUSIC_ON: return prefs.music_on ? "ON" : "OFF";
    case SET_SFX_ON: return prefs.sfx_on ? "ON" : "OFF";
    case SET_ROTARY: return ROTARY_NAMES[prefs.rotary];
#if !BOARD_SMK37
    case SET_LED: return prefs.led_dim ? "DIM" : "NORMAL";
#endif
    case SET_DEFAULTS:
    case SET_RECORDS: return "PLAY >";
    default:
        percent = (uint16_t)((row == SET_MUSIC_LEVEL ? prefs.music_level : prefs.sfx_level) * 10u);
        digits = percent == 100u ? 3u : percent >= 10u ? 2u : 1u;
        fmt_num(buf, percent, digits);
        buf[digits] = '%'; buf[digits + 1u] = 0;
        return buf;
    }
}

static void settings_center(int32_t y, const char *text, uint16_t fg, uint16_t bg)
{
    cv_text_bg((240 - text_w(&FONT_S, text)) / 2, y, &FONT_S, text, fg, bg);
}

static void settings_draw(void)
{
    uint32_t strip, r;
    uint16_t bg = RGB(7, 9, 15), panel = RGB(14, 18, 28), accent = RGB(255, 215, 70);
    for (strip = 0u; strip < 2u; strip++) {
        int32_t sy = (int32_t)strip * 120;
        cv_begin(240, 120, bg);
        if (strip == 0u) {
            cv_rect(0, 0, 240, 24, panel);
            settings_center(4, "SETTINGS", accent, panel);
        }
        if (settings_confirm) {
            const char *title = settings_row == SET_RECORDS ? "CLEAR ALL RECORDS?" : "RESET SETTINGS?";
            const char *detail = settings_row == SET_RECORDS ? "THIS CANNOT BE UNDONE" : "RECORDS WILL BE KEPT";
            if (strip == 0u) {
                settings_center(51, title, C_WHITE, bg);
                settings_center(82, detail, RGB(180, 190, 210), bg);
            } else {
                uint16_t no_bg = settings_yes ? panel : accent;
                uint16_t yes_bg = settings_yes ? RGB(255, 120, 110) : panel;
                cv_rect(22, 10, 90, 34, no_bg);
                cv_rect(128, 10, 90, 34, yes_bg);
                cv_text_bg(67 - text_w(&FONT_S, "NO") / 2, 19, &FONT_S, "NO", settings_yes ? C_WHITE : bg, no_bg);
                cv_text_bg(173 - text_w(&FONT_S, "YES") / 2, 19, &FONT_S, "YES", settings_yes ? bg : C_WHITE, yes_bg);
#if BOARD_SMK37
                settings_center(67, "K6/OCT:CHOOSE", RGB(160, 180, 205), bg);
                settings_center(86, "PLAY:OK PATCH:CANCEL", C_WHITE, bg);
#else
                settings_center(67, "K2/OCT:CHOOSE", RGB(160, 180, 205), bg);
                settings_center(86, "PLAY:OK HOME:CANCEL", C_WHITE, bg);
#endif
            }
        } else {
            for (r = 0u; r < SET_ROWS; r++) {
                int32_t y = 27 + (int32_t)r * 22 - sy;
                uint16_t row_bg = r == settings_row ? RGB(36, 45, 63) : panel;
                char value_buf[6];
                const char *value;
                if (y + 20 <= 0 || y >= 120) continue;
                value = settings_value((uint8_t)r, value_buf);
                cv_rect(6, y, 228, 20, row_bg);
                if (r == settings_row) cv_rect(6, y, 3, 20, accent);
                cv_text_bg(13, y + 2, &FONT_S, SET_LABELS[r], C_WHITE, row_bg);
                cv_text_bg(226 - text_w(&FONT_S, value), y + 2, &FONT_S, value, accent, row_bg);
            }
            if (strip == 1u) {
#if BOARD_SMK37
                settings_center(88, settings_notice ? settings_notice : "K2/K5:PICK K6:CHANGE", RGB(160, 180, 205), bg);
                settings_center(104, "PLAY:OK PATCH:SAVE", C_WHITE, bg);
#else
                settings_center(88, settings_notice ? settings_notice : "K1:PICK K2:CHANGE", RGB(160, 180, 205), bg);
                settings_center(104, "PLAY:OK HOME:SAVE", C_WHITE, bg);
#endif
            }
        }
        cv_blit(0, (uint32_t)sy);
    }
    lcd_sync();
}

static void settings_enter(void)
{
    settings_row = settings_confirm = settings_yes = 0u;
    settings_notice = 0;
    fm1_led_key(BTN_PLAY, 1);
    arcade_set_leds((1u << BTN_HOME) | (1u << BTN_EDIT) | (1u << BTN_ENV) |
                    (1u << BTN_SEL) | (1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP),
                    MASK_KEY_C | MASK_KEY_E | MASK_KEY_UP | MASK_KEY_D);
    settings_draw();
}

static void settings_clear_records(void)
{
    uint32_t i;
    for (i = 0u; i < MAX_GAMES_SLOTS; i++) {
        if (save_data.hi[i]) {
            save_data.hi[i] = 0u;
            scores_dirty = 1u;
        }
    }
    arcade_save_when_silent();
}

static void settings_adjust(int32_t delta, uint8_t activate)
{
    arcade_prefs_t before = prefs;
    int32_t level;
    if (delta > (int32_t)PREF_VOLUME_MAX) delta = PREF_VOLUME_MAX;
    if (delta < -(int32_t)PREF_VOLUME_MAX) delta = -(int32_t)PREF_VOLUME_MAX;
    switch (settings_row) {
    case SET_MUSIC_ON: prefs.music_on = activate ? !prefs.music_on : delta > 0; break;
    case SET_SFX_ON: prefs.sfx_on = activate ? !prefs.sfx_on : delta > 0; break;
    case SET_MUSIC_LEVEL:
    case SET_SFX_LEVEL:
        if (activate) break;
        level = (settings_row == SET_MUSIC_LEVEL ? prefs.music_level : prefs.sfx_level) + delta;
        if (level < 0) level = 0;
        if (level > (int32_t)PREF_VOLUME_MAX) level = PREF_VOLUME_MAX;
        if (settings_row == SET_MUSIC_LEVEL) prefs.music_level = (uint8_t)level;
        else prefs.sfx_level = (uint8_t)level;
        break;
    case SET_ROTARY:
        level = ((int32_t)prefs.rotary + (activate ? 1 : delta)) % (int32_t)PREF_ROTARY_COUNT;
        if (level < 0) level += PREF_ROTARY_COUNT;
        prefs.rotary = (uint8_t)level;
        break;
#if !BOARD_SMK37
    case SET_LED: prefs.led_dim = activate ? !prefs.led_dim : delta < 0; break;
#endif
    case SET_DEFAULTS:
    case SET_RECORDS:
        if (activate) { settings_confirm = 1u; settings_yes = 0u; }
        break;
    }
    if (memcmp(&before, &prefs, sizeof prefs) != 0) {
        prefs_changed(0u);
        sfx_turn();
    }
}

/* Return 1 to leave settings. Edits are applied immediately, then committed
 * together at HOME; confirmation always begins on NO. */
static int settings_tick(const arcade_input_t *in)
{
    uint32_t btns = in->down_btns, keys = in->down_keys;
    int32_t move = in->turn, change = in->enc_knob[1];
    if ((btns & (1u << BTN_ENV)) || (keys & MASK_KEY_UP)) move--;
    if ((btns & (1u << BTN_SEL)) || (keys & MASK_KEY_D)) move++;
    if ((btns & (1u << BTN_OCT_DOWN)) || (keys & MASK_KEY_C)) change--;
    if ((btns & (1u << BTN_OCT_UP)) || (keys & MASK_KEY_E)) change++;
    if (settings_confirm) {
        if (btns & ((1u << BTN_HOME) | (1u << BTN_EDIT))) settings_confirm = 0u;
        else if (btns & (1u << BTN_PLAY)) {
            if (settings_yes) {
                if (settings_row == SET_RECORDS) {
                    settings_clear_records();
                    settings_notice = "RECORDS CLEARED";
                } else {
                    prefs_defaults();
                    settings_notice = "DEFAULTS APPLIED";
                }
                sfx_check();
            }
            settings_confirm = 0u;
        } else if (change || move) settings_yes = (change ? change : move) > 0;
        else return 0;
        settings_draw();
        return 0;
    }
    if (btns & ((1u << BTN_HOME) | (1u << BTN_EDIT))) return 1;
    if (!move && !change && !(btns & (1u << BTN_PLAY))) return 0;
    settings_notice = 0;
    if (move) {
        int32_t next = ((int32_t)settings_row + move % (int32_t)SET_ROWS) % (int32_t)SET_ROWS;
        if (next < 0) next += SET_ROWS;
        settings_row = (uint8_t)next;
        sfx_turn();
    } else if (btns & (1u << BTN_PLAY)) settings_adjust(0, 1u);
    else if (change) settings_adjust(change, 0u);
    settings_draw();
    return 0;
}
