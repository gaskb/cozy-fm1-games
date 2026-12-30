/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the real arcade code, using the platform's host storage and audio. */
#include <assert.h>
#define DINGHY_HOST 1
#define ARCADE_SCORE_TEST 1
#define main host_app_main
#include "../firmware/src/dinghy.c"
#undef main

static void reset_scores(void)
{
    memset(&save_data, 0, sizeof save_data);
    memset(host_set, 0, sizeof host_set);
    memset(host_blob, 0, sizeof host_blob);
    scores_dirty = scores_flush_req = scores_save_attempts = 0u;
    host_save_attempts = host_save_failures = 0u;
    fm1_ms = 0u;
}

static void render_audio(uint32_t blocks)
{
    uint32_t i;
    int32_t audio[2u * HALF_FRAMES];
    for (i = 0; i < blocks; i++) {
        memset(audio, 0, sizeof audio);
        app_audio(audio, HALF_FRAMES);
        fm1_ms += 6u;
        arcade_poll_scores();
    }
}

static void test_legacy(void)
{
    uint16_t legacy[13];
    arcade_save_t saved;
    uint32_t i;

    reset_scores();
    for (i = 0; i < 13u; i++) legacy[i] = (uint16_t)(100u + i);
    assert(settings_save(legacy, sizeof legacy) == 0);
    arcade_load_scores();
    assert(save_data.version == SAVE_DATA_VER && scores_dirty && scores_flush_req);
    for (i = 0; i < 13u; i++) assert(save_data.hi[i] == legacy[i]);
    for (i = 13u; i < MAX_GAMES_SLOTS; i++) assert(save_data.hi[i] == 0u);
    render_audio(150u);
    assert(!scores_dirty && !scores_flush_req);
    assert(settings_load(&saved, sizeof saved) == 0);
    assert(memcmp(&saved, &save_data, sizeof saved) == 0);
}

static void test_current_and_invalid(void)
{
    arcade_save_t fixture = { .version = SAVE_DATA_VER };
    reset_scores();
    fixture.hi[GID_2048] = 65535u;
    fixture.hi[MAX_GAMES_SLOTS - 1u] = 123u;
    assert(settings_save(&fixture, sizeof fixture) == 0);
    arcade_load_scores();
    assert(memcmp(&save_data, &fixture, sizeof fixture) == 0);
    assert(!scores_dirty && !scores_flush_req);

    fixture.version = SAVE_DATA_VER + 1u;
    assert(settings_save(&fixture, sizeof fixture) == 0);
    arcade_load_scores();
    assert(save_data.version == SAVE_DATA_VER && save_data.hi[GID_2048] == 0u);
    assert(!scores_dirty && !scores_flush_req);

    reset_scores();
    host_set[0] = 1u;
    host_set[1] = 2u; /* corrupt/unsupported length */
    arcade_load_scores();
    assert(save_data.version == SAVE_DATA_VER && save_data.hi[GID_SNAKE] == 0u);
    assert(!scores_dirty && !scores_flush_req);

    reset_scores();
    arcade_load_scores();
    assert(save_data.version == SAVE_DATA_VER && !scores_dirty && !scores_flush_req);
}

static void test_home_and_retries(void)
{
    arcade_save_t saved;
    uint32_t attempt;
    reset_scores();
    arcade_load_scores();
    arcade_record_hi(GID_2048, 400u);
    sfx_tone(60u, 70u);
    return_to_menu();
    assert(scores_dirty && scores_flush_req && host_save_attempts == 0u);
    render_audio(3u);
    assert(host_save_attempts == 0u); /* including queued SFX and delay */
    host_save_failures = SCORE_SAVE_MAX_ATTEMPTS;
    render_audio(150u);
    assert(host_save_attempts == 1u && scores_dirty);
    arcade_poll_scores();
    assert(host_save_attempts == 1u);
    for (attempt = 1u; attempt < SCORE_SAVE_MAX_ATTEMPTS; attempt++) {
        fm1_ms += SCORE_SAVE_RETRY_MS;
        arcade_poll_scores();
    }
    assert(host_save_attempts == SCORE_SAVE_MAX_ATTEMPTS);
    assert(scores_dirty && !scores_flush_req);
    fm1_ms += 10000u;
    arcade_poll_scores();
    assert(host_save_attempts == SCORE_SAVE_MAX_ATTEMPTS);

    arcade_record_hi(GID_2048, 800u);
    return_to_menu();
    render_audio(2u);
    assert(host_save_attempts == SCORE_SAVE_MAX_ATTEMPTS + 1u);
    assert(!scores_dirty && !scores_flush_req);
    assert(settings_load(&saved, sizeof saved) == 0 && saved.hi[GID_2048] == 800u);
}

static void test_game_over(void)
{
    reset_scores();
    arcade_load_scores();
    arcade_record_hi(GID_SNAKE, 42u);
    sfx_gameover();
    arcade_save_when_silent();
    host_save_failures = 1u;
    render_audio(20u);
    assert(host_save_attempts == 0u);
    render_audio(180u);
    assert(host_save_attempts == 1u && scores_dirty);
    render_audio(200u);
    assert(host_save_attempts == 2u && !scores_dirty && !scores_flush_req);
}

int main(void)
{
    test_legacy();
    test_current_and_invalid();
    test_home_and_retries();
    test_game_over();
    puts("Arcade score tests passed");
    return 0;
}
