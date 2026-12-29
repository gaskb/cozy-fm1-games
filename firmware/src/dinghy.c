/* SPDX-License-Identifier: GPL-3.0-only */
/* Cozy FM-1 Games (16-in-1):
 *   ARCADE: OutRun, Galaga, Arkanoid, Frogger, Circus Charlie, Dino Run, Flappy Bird
 *   MAZE:   Snake, Pac-Man, Lady Bug, Dig Dug
 *   PUZZLE: Tetris, 2048
 *   FM-1:   Synth Hero, Synth Simon, Gorillas
 * Built on Dinghy (Felucca / SLOOP platform).
 *
 * Rules of the road (no FPU, no libgcc): integers only, no float, no 64-bit division.
 */
#define APP_NAME "ARCADE"
#define CV_MAX (240u * 120u)
static void app_idle(void);
#define LCD_IDLE app_idle
#include "platform.c"

#include "arcade_common.h"
#include "arcade_prefs.h"
#include "arcade_audio.h"
#include "game_snake.h"
#include "game_tetris.h"
#include "game_arkanoid.h"
#include "game_outrun.h"
#include "game_hero.h"
#include "game_frogger.h"
#include "game_galaga.h"
#include "game_pacman.h"
#include "game_dino.h"
#include "game_flappy.h"
#include "game_circus.h"
#include "game_ladybug.h"
#include "game_digdug.h"
#include "game_gorillas.h"
#include "game_simon.h"
#include "game_2048.h"
#include "arcade_settings_ui.h"

static void app_idle(void)
{
    /* Keep DMA fast; polling happens in app_main */
}

#define BTN_MASK_DPAD   ((1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP) | (1u << BTN_ENV) | (1u << BTN_SEL))
#define BTN_MASK_LR     ((1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP))
#define KEY_MASK_DPAD   (MASK_KEY_C | MASK_KEY_D | MASK_KEY_E | MASK_KEY_UP)
#define KEY_MASK_DPAD_F (KEY_MASK_DPAD | MASK_KEY_F)

/* Single source of truth for all games (stored in Flash).
 * Order here defines the order inside ALL and each category tab;
 * high scores are indexed by stable .id so reordering never breaks saves. */
static const game_desc_t GAMES[] = {
    /* FM-1 native showcase */
    { GID_GORILLAS, CAT_FM1,    "GORILLAS",       RGB(255, 195, 65),
      BTN_MASK_DPAD | (1u << BTN_REC) | (1u << BTN_FX), KEY_MASK_DPAD_F,
      gorillas_enter, gorillas_tick },
    { GID_SIMON,    CAT_FM1,    "SYNTH SIMON",    RGB(120, 245, 255),
      BTN_MASK_LR | (1u << BTN_REC), 0u,
      simon_enter, simon_tick },
    { GID_HERO,     CAT_FM1,    "SYNTH HERO",     RGB(255, 90, 210),
      BTN_MASK_LR, MASK_KEY_WHITE_ALL,
      hero_enter, hero_tick },

    /* Puzzle */
    { GID_2048,     CAT_PUZZLE, "2048",           RGB(255, 200, 75),
      BTN_MASK_DPAD, KEY_MASK_DPAD,
      g2048_enter, g2048_tick },
    { GID_TETRIS,   CAT_PUZZLE, "TETRIS",         RGB(60, 230, 255),
      BTN_MASK_DPAD | (1u << BTN_FX) | (1u << BTN_REC), KEY_MASK_DPAD_F,
      tetris_enter, tetris_tick },

    /* Arcade */
    { GID_OUTRUN,   CAT_ARCADE, "OUTRUN",         RGB(255, 70, 90),
      BTN_MASK_DPAD | (1u << BTN_FX), KEY_MASK_DPAD_F,
      outrun_enter, outrun_tick },
    { GID_ARKANOID, CAT_ARCADE, "ARKANOID",       RGB(255, 170, 70),
      BTN_MASK_LR, MASK_KEY_C | MASK_KEY_E | MASK_KEY_F | MASK_KEY_UP,
      arkanoid_enter, arkanoid_tick },
    { GID_GALAGA,   CAT_ARCADE, "GALAGA",         RGB(100, 220, 255),
      BTN_MASK_LR | (1u << BTN_ENV), MASK_KEY_C | MASK_KEY_E | MASK_KEY_F | MASK_KEY_UP,
      galaga_enter, galaga_tick },
    { GID_FROGGER,  CAT_ARCADE, "FROGGER",        RGB(80, 255, 100),
      BTN_MASK_DPAD, KEY_MASK_DPAD,
      frogger_enter, frogger_tick },
    { GID_CIRCUS,   CAT_ARCADE, "CIRCUS CHARLIE", RGB(255, 100, 75),
      BTN_MASK_LR | (1u << BTN_ENV) | (1u << BTN_FX), MASK_KEY_C | MASK_KEY_E | MASK_KEY_F | MASK_KEY_UP,
      circus_enter, circus_tick },
    { GID_DINO,     CAT_ARCADE, "DINO RUN",       RGB(160, 240, 160),
      (1u << BTN_ENV) | (1u << BTN_SEL), KEY_MASK_DPAD_F,
      dino_enter, dino_tick },
    { GID_FLAPPY,   CAT_ARCADE, "FLAPPY BIRD",    RGB(255, 220, 50),
      (1u << BTN_ENV), KEY_MASK_DPAD_F,
      flappy_enter, flappy_tick },

    /* Maze */
    { GID_SNAKE,    CAT_MAZE,   "SNAKE",          RGB(110, 255, 120),
      BTN_MASK_DPAD | (1u << BTN_FX) | (1u << BTN_LFO), KEY_MASK_DPAD,
      snake_enter, snake_tick },
    { GID_PACMAN,   CAT_MAZE,   "PAC-MAN",        RGB(255, 230, 40),
      BTN_MASK_DPAD, KEY_MASK_DPAD,
      pacman_enter, pacman_tick },
    { GID_LADYBUG,  CAT_MAZE,   "LADY BUG",       RGB(255, 85, 110),
      BTN_MASK_DPAD, KEY_MASK_DPAD,
      ladybug_enter, ladybug_tick },
    { GID_DIGDUG,   CAT_MAZE,   "DIG DUG",        RGB(255, 175, 65),
      BTN_MASK_DPAD | (1u << BTN_REC), KEY_MASK_DPAD_F,
      digdug_enter, digdug_tick }
};

#define NUM_GAMES ((uint32_t)(sizeof(GAMES) / sizeof(GAMES[0])))
#define MENU_VISIBLE_ROWS 5u

static int8_t  active_game = -1; /* -1 = menu, 0..NUM_GAMES-1 = index in GAMES[] */
static uint8_t menu_cat = CAT_ALL;
static uint8_t settings_active;
static uint8_t menu_sel[NUM_CATS] = {0u, 0u, 0u, 0u, 0u};
static uint8_t menu_top[NUM_CATS] = {0u, 0u, 0u, 0u, 0u};

static uint32_t menu_build_list(uint8_t cat, uint8_t *out_idx)
{
    uint32_t i, n = 0u;
    for (i = 0u; i < NUM_GAMES; i++) {
        if (cat == CAT_ALL || GAMES[i].cat == cat) {
            out_idx[n++] = (uint8_t)i;
        }
    }
    return n;
}

static void fmt_hi_label(char *dst, uint16_t hi)
{
    if (hi >= 10000u) {
        dst[0] = 'H';
        dst[1] = 'I';
        fmt_num(dst + 2, hi, 5u);
    } else {
        dst[0] = 'H';
        dst[1] = 'I';
        dst[2] = ' ';
        fmt_num(dst + 3, hi, 4u);
    }
}

static uint8_t arcade_save_status(void)
{
    uint8_t status = prefs_save_status();
    if (scores_dirty && scores_save_attempts >= SCORE_SAVE_MAX_ATTEMPTS && !scores_flush_req) return 2u;
    if (status == 0u && scores_flush_req) return 1u;
    return status;
}

static void draw_menu_footer(int32_t y)
{
    uint16_t bg = RGB(12, 15, 22), fg = RGB(150, 168, 192);
    uint8_t status = arcade_save_status();
#if BOARD_SMK37
    const char *first = "K5:PICK K6:TAB PLAY:GO";
    const char *second = status == 2u ? "PARA:SETTINGS SAVE ERROR" :
                         status == 1u ? "PARA:SETTINGS SAVING" : "PARA:SETTINGS ARP:RANDOM";
#else
    const char *first = "K1:PICK K2:TAB PLAY:GO";
    const char *second = status == 2u ? "EDIT:SETTINGS SAVE ERROR" :
                         status == 1u ? "EDIT:SETTINGS SAVING" : "EDIT:SETTINGS ARP:RANDOM";
#endif
    cv_rect(0, y, 240, 1, RGB(34, 42, 60));
    cv_rect(0, y + 1, 240, 30, bg);
    cv_text_bg((240 - text_w(&FONT_S, first)) / 2, y + 1, &FONT_S, first, fg, bg);
    cv_text_bg((240 - text_w(&FONT_S, second)) / 2, y + 15, &FONT_S, second, fg, bg);
}

static void refresh_menu_footer(void)
{
    cv_begin(240, 31, RGB(12, 15, 22));
    draw_menu_footer(0);
    cv_blit(0, 209u);
    lcd_sync();
}

static void draw_menu(void)
{
    static const char *const CAT_NAMES[NUM_CATS] = { "ALL", "ARCADE", "MAZE", "PUZZLE", "FM-1" };
    static const uint16_t CAT_COLS[NUM_CATS] = {
        RGB(255, 215, 70),
        RGB(255, 110, 95),
        RGB(110, 255, 130),
        RGB(80, 220, 255),
        RGB(255, 115, 225)
    };
    static const int16_t TAB_X[NUM_CATS] = { 2, 38, 94, 140, 196 };
    static const int16_t TAB_W[NUM_CATS] = { 34, 54, 44, 54, 42 };

    uint8_t list[MAX_GAMES_SLOTS];
    uint32_t count = menu_build_list(menu_cat, list);
    uint8_t sel, top;
    uint32_t strip, row, c;
    const char *ver_str = "16-IN-1 v" APP_VER;

    if (count == 0u) return;
    if (menu_sel[menu_cat] >= count) menu_sel[menu_cat] = (uint8_t)(count - 1u);
    sel = menu_sel[menu_cat];
    top = menu_top[menu_cat];
    if (sel < top) top = sel;
    if (sel >= top + MENU_VISIBLE_ROWS) top = (uint8_t)(sel - (MENU_VISIBLE_ROWS - 1u));
    if (count <= MENU_VISIBLE_ROWS) top = 0u;
    else if (top > count - MENU_VISIBLE_ROWS) top = (uint8_t)(count - MENU_VISIBLE_ROWS);
    menu_top[menu_cat] = top;

    bgm_set(0u);
    fm1_led_key(BTN_PLAY, 1);
    arcade_set_leds(
        (1u << BTN_OCT_DOWN) | (1u << BTN_OCT_UP) |
        (1u << BTN_ENV) | (1u << BTN_SEL) |
        (1u << BTN_ARP) | (1u << BTN_REC) | (1u << BTN_EDIT),
        KEY_MASK_DPAD_F
    );

    /* Render 240x240 menu in two flicker-free 240x120 strips */
    for (strip = 0u; strip < 2u; strip++) {
        int32_t sy = (int32_t)(strip * 120u);
        cv_begin(240, 120, RGB(7, 9, 15));

        if (strip == 0u) {
            /* Header bar (y = 0..22) */
            int32_t vw = text_w(&FONT_S, ver_str);
            cv_rect(0, 0, 240, 22, RGB(14, 18, 28));
            cv_text_bg(6, 3, &FONT_S, "COZY FM-1", RGB(255, 215, 70), RGB(14, 18, 28));
            cv_text_bg(234 - vw, 3, &FONT_S, ver_str, RGB(130, 148, 172), RGB(14, 18, 28));

            /* Category tab bar (y = 25..46) */
            for (c = 0u; c < NUM_CATS; c++) {
                int32_t tx = TAB_X[c];
                int32_t tw = TAB_W[c];
                int32_t lw = text_w(&FONT_S, CAT_NAMES[c]);
                int32_t lx = tx + (tw - lw) / 2;
                if (c == menu_cat) {
                    cv_rect(tx, 25, tw, 21, CAT_COLS[c]);
                    cv_text_bg(lx, 28, &FONT_S, CAT_NAMES[c], RGB(10, 12, 18), CAT_COLS[c]);
                } else {
                    cv_rect(tx, 25, tw, 21, RGB(26, 32, 46));
                    cv_rect(tx + 1, 26, tw - 2, 19, RGB(14, 18, 26));
                    cv_text_bg(lx, 28, &FONT_S, CAT_NAMES[c], RGB(145, 160, 185), RGB(14, 18, 26));
                }
            }
            cv_rect(0, 48, 240, 1, RGB(34, 42, 60));
        }

        /* Visible game rows (y = 53 + row * 31, h = 28) */
        for (row = 0u; row < MENU_VISIBLE_ROWS && (top + row) < count; row++) {
            uint32_t lidx = top + row;
            const game_desc_t *g = &GAMES[list[lidx]];
            int32_t y = 53 + (int32_t)row * 31 - sy;
            int is_sel = (lidx == sel);
            uint16_t bg = is_sel ? RGB(26, 36, 56) : RGB(13, 17, 26);
            uint16_t border = is_sel ? g->color : RGB(36, 44, 62);
            char hi_buf[10];
            int32_t hw;

            if (y + 28 <= 0 || y >= 120) continue;

            fmt_hi_label(hi_buf, save_data.hi[g->id]);
            hw = text_w(&FONT_S, hi_buf);

            cv_rect(6, y, 216, 28, border);
            cv_rect(8, y + 2, 212, 24, bg);
            cv_rect(8, y + 2, 4, 24, g->color);
            cv_text_bg(17, y + 6, &FONT_S, g->name, is_sel ? C_WHITE : g->color, bg);
            cv_text_bg(214 - hw, y + 6, &FONT_S, hi_buf, RGB(220, 218, 175), bg);
        }

        /* Dynamic vertical scrollbar (x = 228, y = 53..205, h = 152) */
        {
            int32_t sb_y = 53 - sy;
            int32_t sb_h = 152;
            cv_rect(228, sb_y, 5, sb_h, RGB(22, 27, 40));
            if (count > MENU_VISIBLE_ROWS) {
                uint32_t th = (152u * MENU_VISIBLE_ROWS) / count;
                uint32_t max_top = count - MENU_VISIBLE_ROWS;
                uint32_t ty;
                if (th < 18u) th = 18u;
                ty = ((152u - th) * top) / max_top;
                cv_rect(228, sb_y + (int32_t)ty, 5, (int32_t)th, CAT_COLS[menu_cat]);
            } else {
                cv_rect(228, sb_y, 5, sb_h, RGB(50, 62, 86));
            }
        }

        if (strip == 1u) draw_menu_footer(89);

        cv_blit(0, (uint32_t)sy);
    }
    lcd_sync();
}

static void launch_game(uint8_t game_idx)
{
    const game_desc_t *g;
    if (game_idx >= NUM_GAMES) return;
    g = &GAMES[game_idx];
    active_game = (int8_t)game_idx;
    arcade_set_leds((1u << BTN_HOME) | g->led_btns, g->led_keys);
    g->enter();
}

static void return_to_menu(void)
{
    active_game = -1;
    bgm_set(0u);
    arcade_save_when_silent();
    draw_menu();
}

static void arcade_poll_scores(void)
{
    if (scores_flush_req && arcade_audio_silent()) arcade_flush_scores();
}

/* Only the quiet arcade menu commits preference writes; editing is coalesced
 * until HOME and category changes settle before writing to flash. */
static void arcade_poll_prefs(void)
{
    if (active_game < 0 && !settings_active && arcade_audio_silent()) prefs_flush();
}

static void arcade_poll_saves(void)
{
    uint8_t before = arcade_save_status();
    arcade_poll_scores();
    arcade_poll_prefs();
    if (active_game < 0 && !settings_active && before != arcade_save_status()) refresh_menu_footer();
}

/* Shared by the main loop and host regression tests. */
static void arcade_dispatch_input(const arcade_input_t *in)
{
    if (settings_active) {
        if (settings_tick(in)) {
            settings_active = 0u;
            prefs_commit();
            menu_cat = prefs.category;
            arcade_save_when_silent();
            draw_menu();
        }
        return;
    }
    if (active_game < 0) {
        uint8_t list[MAX_GAMES_SLOTS];
        uint32_t count = menu_build_list(menu_cat, list);
        int32_t tab_delta = 0;

        if (in->down_btns & (1u << BTN_EDIT)) {
            settings_active = 1u;
            settings_enter();
            return;
        }
        if (in->enc_knob[1] > 0 || (in->down_btns & (1u << BTN_OCT_UP)) || (in->down_keys & MASK_KEY_E)) {
            tab_delta = 1;
        } else if (in->enc_knob[1] < 0 || (in->down_btns & (1u << BTN_OCT_DOWN)) || (in->down_keys & MASK_KEY_C)) {
            tab_delta = -1;
        }

        if (tab_delta != 0) {
            menu_cat = (uint8_t)((menu_cat + (tab_delta > 0 ? 1u : (NUM_CATS - 1u))) % NUM_CATS);
            prefs_set_category(menu_cat);
            sfx_turn();
            draw_menu();
            return;
        }

        if (count > 0u) {
            int32_t list_delta = in->turn;
            if ((in->down_keys & MASK_KEY_D) || (in->down_btns & (1u << BTN_SEL)))  list_delta += 1;
            if ((in->down_keys & MASK_KEY_UP) || (in->down_btns & (1u << BTN_ENV))) list_delta -= 1;

            if (list_delta != 0) {
                int32_t next = ((int32_t)menu_sel[menu_cat] + list_delta) % (int32_t)count;
                if (next < 0) next += (int32_t)count;
                menu_sel[menu_cat] = (uint8_t)next;
                sfx_turn();
                draw_menu();
            } else if (in->down_btns & (1u << BTN_ARP)) {
                uint32_t pick = arcade_rand() % count;
                menu_sel[menu_cat] = (uint8_t)pick;
                sfx_start();
                launch_game(list[pick]);
            } else if ((in->down_btns & ((1u << BTN_PLAY) | (1u << BTN_REC))) || (in->down_keys & MASK_KEY_F)) {
                sfx_start();
                launch_game(list[menu_sel[menu_cat]]);
            }
        }
        return;
    }

    arcade_input_t game_input = *in;
    game_input.turn = prefs_game_turn(in);
    if (GAMES[active_game].tick(&game_input)) return_to_menu();
}

static void app_main(void)
{
    uint32_t prev_keys = 0u;

    arcade_load_scores();
    prefs_load();
    menu_cat = prefs.category;

    active_game = -1;
    draw_menu();

    for (;;) {
        arcade_input_t in;
        uint32_t released_btns = 0u;

        platform_poll();

        in.down_btns   = fm1_input_edges(&released_btns);
        in.held_btns   = fm1_in.buttons;
        in.held_keys   = fm1_in.notes;
        in.down_keys   = in.held_keys & ~prev_keys;
        prev_keys      = in.held_keys;
        in.enc_select  = fm1_enc_take(ENC_SELECT);
        in.enc_algo    = fm1_enc_take(ENC_ALGORITHM);
        in.enc_presets = fm1_enc_take(ENC_PRESETS);
        in.enc_knob[0] = fm1_enc_take(ENC_KNOB1);
        in.enc_knob[1] = fm1_enc_take(ENC_KNOB2);
        in.enc_knob[2] = fm1_enc_take(ENC_KNOB3);
        in.enc_knob[3] = fm1_enc_take(ENC_KNOB4);
        in.turn        = in.enc_knob[0] + in.enc_select;


        /* Process deferred flash writes before dispatching new input. */
        arcade_poll_saves();

        arcade_dispatch_input(&in);
    }
}
