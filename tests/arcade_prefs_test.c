/* SPDX-License-Identifier: GPL-3.0-only */
/* Settings interaction, independent mixer channels, validation and flash retries. */
#include <assert.h>
#define DINGHY_HOST 1
#define ARCADE_PREFS_TEST 1
#define main host_app_main
#include "../firmware/src/dinghy.c"
#undef main

static void dispatch(arcade_input_t input)
{
    arcade_dispatch_input(&input);
}

static void press(uint32_t button)
{
    dispatch((arcade_input_t){.down_btns = 1u << button});
}

static void move_to(uint8_t row)
{
    dispatch((arcade_input_t){.turn = (int32_t)row - settings_row});
    assert(settings_row == row);
}

static void change(int32_t delta)
{
    dispatch((arcade_input_t){.enc_knob = {0, delta, 0, 0}});
}

static void render_quiet(void)
{
    uint32_t i;
    int32_t audio[HALF_FRAMES * 2u];
    for (i = 0u; i < 250u; i++) {
        memset(audio, 0, sizeof audio);
        app_audio(audio, HALF_FRAMES);
    }
    assert(arcade_audio_silent());
}

static void reset_fixture(void)
{
    memset(host_set, 0, sizeof host_set);
    memset(host_blob, 0, sizeof host_blob);
    memset(&save_data, 0, sizeof save_data);
    scores_dirty = scores_flush_req = scores_save_attempts = 0u;
    active_game = -1; settings_active = 0u;
    host_blob_attempts = host_blob_failures = 0u;
    fm1_ms = 0u;
    arcade_load_scores();
    prefs_load();
    menu_cat = prefs.category;
    draw_menu();
}

static void test_defaults_and_validation(void)
{
    arcade_prefs_t fixture = PREF_DEFAULTS;
    reset_fixture();
    assert(memcmp(&prefs, &PREF_DEFAULTS, sizeof prefs) == 0);
    assert(prefs_music_gain == 256u && prefs_sfx_gain == 256u && !prefs_dirty);
    fixture.version = PREF_VERSION + 1u;
    fixture.music_level = 1u;
    assert(blob_save(PREF_BLOB_SLOT, &fixture, sizeof fixture) == 0);
    prefs_load();
    assert(memcmp(&prefs, &PREF_DEFAULTS, sizeof prefs) == 0);

    fixture = PREF_DEFAULTS;
    fixture.music_level = 255u; fixture.sfx_level = 4u;
    fixture.music_on = 3u; fixture.sfx_on = 0u;
    fixture.rotary = 99u; fixture.led_dim = 9u; fixture.category = 12u;
    assert(blob_save(PREF_BLOB_SLOT, &fixture, sizeof fixture) == 0);
    prefs_load();
    assert(prefs.music_level == 10u && prefs.music_on == 1u && prefs_music_gain == 256u);
    assert(prefs.sfx_level == 4u && prefs.sfx_on == 0u && prefs_sfx_gain == 0u);
    assert(prefs.rotary == PREF_ROTARY_BOTH && prefs.led_dim == 0u && prefs.category == CAT_ALL);

    host_blob[PREF_BLOB_SLOT][1] = 2u; /* corrupt length */
    prefs_load();
    assert(memcmp(&prefs, &PREF_DEFAULTS, sizeof prefs) == 0);
}

static void test_ui_and_persistence(void)
{
    arcade_save_t original = {.version = SAVE_DATA_VER};
    arcade_prefs_t stored;
    reset_fixture();
    original.hi[GID_SNAKE] = 33u; original.hi[GID_2048] = 2048u;
    assert(settings_save(&original, sizeof original) == 0);
    arcade_load_scores();
    press(BTN_EDIT);
    assert(settings_active && settings_row == SET_MUSIC_ON);
    press(BTN_PLAY);
    assert(!prefs.music_on && prefs_music_gain == 0u);
    move_to(SET_MUSIC_LEVEL);
    change(-4);
    assert(prefs.music_level == 6u && prefs_music_gain == 0u);
    move_to(SET_MUSIC_ON); press(BTN_PLAY);
    assert(prefs.music_on && prefs_music_gain == 154u);
    move_to(SET_SFX_ON); press(BTN_PLAY);
    move_to(SET_SFX_LEVEL); change(-7);
    assert(!prefs.sfx_on && prefs.sfx_level == 3u && prefs_sfx_gain == 0u);
    move_to(SET_ROTARY); change(2);
    assert(prefs.rotary == PREF_ROTARY_SELECT);
#if !BOARD_SMK37
    move_to(SET_LED); change(-1);
    assert(prefs.led_dim && host_led_dim_mode);
#endif
    assert(prefs_dirty && !host_blob_attempts);
    render_quiet(); fm1_ms += 10000u; arcade_poll_prefs();
    assert(!host_blob_attempts); /* no writes during editing */
    press(BTN_HOME);
    assert(!settings_active && active_game < 0);
    render_quiet(); arcade_poll_prefs();
    assert(host_blob_attempts == 1u && prefs_save_status() == 0u);
    assert(blob_load(PREF_BLOB_SLOT, &stored, sizeof stored) == 0);
    prefs_load();
    assert(memcmp(&stored, &prefs, sizeof prefs) == 0);
    assert(prefs_music_gain == 154u && prefs_sfx_gain == 0u);
    arcade_load_scores();
    assert(memcmp(&save_data, &original, sizeof original) == 0);

    /* The menu still navigates with both encoders; games use the preference. */
    press(BTN_OCT_UP);
    assert(menu_cat == CAT_ARCADE && prefs.category == CAT_ARCADE);
    render_quiet();
    fm1_ms = prefs_changed_ms + PREF_CATEGORY_SETTLE_MS - 1u;
    arcade_poll_prefs();
    assert(host_blob_attempts == 1u);
    fm1_ms++;
    arcade_poll_prefs();
    assert(host_blob_attempts == 2u);
    prefs_load(); menu_cat = prefs.category;
    assert(menu_cat == CAT_ARCADE);

    /* Test the actual game dispatch with SELECT-only steering in Arkanoid. */
    uint32_t i;
    for (i = 0u; i < NUM_GAMES; i++) if (GAMES[i].id == GID_ARKANOID) break;
    assert(i < NUM_GAMES);
    launch_game((uint8_t)i); press(BTN_PLAY);
    int32_t x = ark.pad_x;
    dispatch((arcade_input_t){.enc_knob = {1, 0, 0, 0}, .turn = 1});
    assert(ark.pad_x == x);
    dispatch((arcade_input_t){.enc_select = 1, .turn = 1});
    assert(ark.pad_x == x + 14);
    press(BTN_HOME);
}

static void test_confirmations(void)
{
    arcade_save_t original = {.version = SAVE_DATA_VER};
    reset_fixture();
    original.hi[GID_HERO] = 55u;
    assert(settings_save(&original, sizeof original) == 0);
    arcade_load_scores();
    press(BTN_EDIT); press(BTN_PLAY); /* mute music */
    move_to(SET_DEFAULTS); press(BTN_PLAY);
    assert(settings_confirm && !settings_yes);
    press(BTN_PLAY); /* default NO */
    assert(!settings_confirm && !prefs.music_on);
    press(BTN_PLAY); change(1); press(BTN_HOME); /* cancel even with YES */
    assert(settings_active && !settings_confirm && !prefs.music_on);
    press(BTN_PLAY); change(1); press(BTN_PLAY);
    assert(memcmp(&prefs, &PREF_DEFAULTS, sizeof prefs) == 0 && save_data.hi[GID_HERO] == 55u);

    move_to(SET_RECORDS); press(BTN_PLAY); press(BTN_PLAY);
    assert(save_data.hi[GID_HERO] == 55u);
    press(BTN_PLAY); change(1); press(BTN_PLAY);
    assert(save_data.hi[GID_HERO] == 0u && scores_dirty && scores_flush_req);
    press(BTN_HOME); render_quiet(); arcade_poll_scores();
    arcade_load_scores();
    assert(save_data.hi[GID_HERO] == 0u);
    assert(memcmp(&prefs, &PREF_DEFAULTS, sizeof prefs) == 0);
}

static void test_retry_and_deferred_save(void)
{
    arcade_save_t saved = {.version = SAVE_DATA_VER};
    arcade_save_t readback;
    reset_fixture();
    saved.hi[GID_DINO] = 100u;
    assert(settings_save(&saved, sizeof saved) == 0);
    arcade_load_scores();
    prefs.music_level = 2u; prefs_changed(0u);
    render_quiet();
    launch_game(0u); /* actual writes are limited to the menu */
    render_quiet(); arcade_poll_prefs();
    assert(host_blob_attempts == 0u);
    press(BTN_HOME); render_quiet();
    host_blob_failures = PREF_MAX_ATTEMPTS;
    arcade_poll_prefs();
    assert(prefs_dirty && host_blob_attempts == 1u);
    arcade_poll_prefs();
    assert(host_blob_attempts == 1u);
    for (uint32_t i = 1u; i < PREF_MAX_ATTEMPTS; i++) {
        fm1_ms += PREF_RETRY_MS; arcade_poll_prefs();
    }
    assert(prefs_save_status() == 2u && host_blob_attempts == PREF_MAX_ATTEMPTS);
    fm1_ms += 5000u; arcade_poll_prefs();
    assert(host_blob_attempts == PREF_MAX_ATTEMPTS);
    assert(settings_load(&readback, sizeof readback) == 0 && memcmp(&saved, &readback, sizeof saved) == 0);
    /* Even reverting to the old value must repair the failed/erased blob. */
    press(BTN_EDIT); move_to(SET_MUSIC_LEVEL); change(8);
    assert(prefs_dirty && prefs.music_level == 10u);
    press(BTN_HOME); render_quiet(); arcade_poll_prefs();
    assert(prefs_save_status() == 0u && host_blob_attempts == PREF_MAX_ATTEMPTS + 1u);
    prefs_load(); assert(prefs.music_level == 10u);
}

static const bgm_ev_t test_events[] = {{0u, 0u, 60u, 100u}, {50u, 0u, 0u, 0u}, {50u, 8u, 0u, 0u}};
static const bgm_track_t test_track = {test_events, sizeof test_events / sizeof test_events[0]};

static uint32_t peak_for(uint8_t music, uint8_t sfx, uint8_t level, uint8_t effect_only)
{
    int32_t audio[HALF_FRAMES * 2u] = {0};
    uint32_t peak = 0u, i;
    prefs.music_on = music; prefs.sfx_on = sfx;
    prefs.music_level = prefs.sfx_level = level; prefs_apply();
    memset(dly_l, 0, sizeof dly_l); memset(dly_r, 0, sizeof dly_r);
    memset(fm_v, 0, sizeof fm_v); sfx_ph = sfx_amp = sfx_rem = 0u;
    sfx_seen = sfx_seq; sfx_gate = 0;
    if (effect_only) { bgm_set(0u); sfx_tone(60u, 100u); }
    else bgm_start(2u, &test_track, 0u);
    app_audio(audio, HALF_FRAMES);
    if (!effect_only) assert(bgm_clock() == HALF_FRAMES); /* muted music still advances */
    for (i = 0u; i < HALF_FRAMES * 2u; i++) {
        uint32_t value = (uint32_t)(audio[i] < 0 ? -audio[i] : audio[i]);
        if (value > peak) peak = value;
    }
    return peak;
}

static void test_mixer(void)
{
    uint32_t full, half;
    reset_fixture();
    full = peak_for(1u, 0u, 10u, 0u);
    half = peak_for(1u, 0u, 5u, 0u);
    assert(full > 0u && half >= full / 2u && half <= full / 2u + 1u);
    assert(peak_for(0u, 1u, 10u, 0u) == 0u);
    full = peak_for(0u, 1u, 10u, 1u);
    half = peak_for(0u, 1u, 5u, 1u);
    assert(full > 0u && half >= full / 2u && half <= full / 2u + 1u);
    assert(peak_for(1u, 0u, 10u, 1u) == 0u);
}

int main(void)
{
    test_defaults_and_validation();
    test_ui_and_persistence();
    test_confirmations();
    test_retry_and_deferred_save();
    test_mixer();
    puts("Arcade preference tests passed");
    return 0;
}
