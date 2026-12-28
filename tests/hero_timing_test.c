/* SPDX-License-Identifier: GPL-3.0-only */
/* Synthetic event fixtures exercise the real chart, sequencer and pause path. */
#include <assert.h>
#define DINGHY_HOST 1
#define main host_app_main
#include "../firmware/src/dinghy.c"
#undef main

static const bgm_ev_t events[] = {
    {0u, 0u, 61u, 100u}, {20u, 0u, 0u, 0u},
    {10u, 0u, 65u, 90u}, {20u, 0u, 0u, 0u},
    {50u, 8u, 0u, 0u}
};
static const bgm_track_t track = {events, sizeof events / sizeof events[0]};

static void render_frames(uint32_t frames)
{
    int32_t audio[HALF_FRAMES * 2u];
    while (frames) {
        uint32_t n = frames < HALF_FRAMES ? frames : HALF_FRAMES;
        memset(audio, 0, sizeof audio);
        app_audio(audio, n);
        frames -= n;
    }
}

static void render_to(uint32_t frame)
{
    assert(frame >= bgm_clock());
    render_frames(frame - bgm_clock());
    assert(bgm_clock() == frame);
}

static int find_note(uint32_t hit_frame)
{
    uint32_t i;
    for (i = 0u; i < HR_MAX_NOTES; i++)
        if (hr.notes[i].active && hr.notes[i].hit_frame == hit_frame) return (int)i;
    return -1;
}

static void tick(uint32_t buttons, uint32_t keys, uint32_t elapsed_ms)
{
    arcade_input_t in = {0};
    in.down_btns = buttons;
    in.down_keys = keys;
    fm1_ms += elapsed_ms;
    assert(hero_tick(&in) == 0);
}

static void verify_pause(uint32_t now)
{
    uint32_t gen = bgm_gen, index = or_ev_idx, wait = or_wait_frames;
    uint32_t lead = bgm_preroll_remaining, next;
    uint16_t misses;
    tick(1u << BTN_PLAY, 0u, 25u);
    next = hr.next_frame;
    misses = hr.misses;
    assert(hr.st == HR_PAUSE && bgm_paused && bgm_clock() == now);
    render_frames(FS);
    tick(0u, 1u << 8, 1000u); /* input while paused must not judge notes */
    assert(bgm_clock() == now && hr.next_frame == next && hr.misses == misses);
    assert(or_ev_idx == index && or_wait_frames == wait && bgm_preroll_remaining == lead);
    tick(1u << BTN_PLAY, 0u, 25u);
    assert(hr.st == HR_PLAY && !bgm_paused && bgm_gen == gen);
}

static void test_mode(uint8_t high)
{
    uint32_t first = HR_TRAVEL_FRAMES;
    uint32_t second = first + 30u * BGM_EVENT_FRAMES;
    uint32_t loop = first + FS;
    int i;
    hero_enter();
    hr.high_mode = high;
    hr_start_track(&track);
    i = find_note(first);
    assert(i >= 0 && hr.notes[i].y == HR_SPAWN_Y);
    assert(hr.notes[i].lane == (high ? 1u : 0u));
    assert(hr.notes[i].is_black == high);

    render_to(first / 2u);
    assert(or_ev_idx == 0u);
    verify_pause(first / 2u);
    render_to(first);
    assert(or_ev_idx == 0u); /* all pre-roll frames consumed, no audio events yet */
    tick(0u, 0u, 700u);
    i = find_note(first);
    assert(i >= 0 && hr.notes[i].y == HR_HIT_Y);
    render_frames(1u);
    assert(or_ev_idx == 1u && fm_v[0].inc != 0u);
    tick(0u, 1u << 8, 0u); /* C#4: a perfect hit in both modes */
    assert(hr.hits == 1u && hr.judge == 1u && hr.score == 21u);
    assert(find_note(first) == -1);

    render_to(second - 2u * BGM_EVENT_FRAMES);
    verify_pause(bgm_clock());
    verify_pause(bgm_clock());
    render_to(second);
    tick(0u, 0u, 200u);
    i = find_note(second);
    assert(i >= 0 && hr.notes[i].y == HR_HIT_Y);
    assert(hr.notes[i].lane == (high ? 5u : 3u));
    tick(0u, 1u << 12, 0u); /* F4 */
    assert(hr.hits == 2u && hr.combo == 2u);

    /* A skipped UI frame doesn't shorten the audio timeline or shift the loop. */
    render_to(loop + FS * 2u);
    tick(0u, 0u, 2700u);
    i = find_note(loop + FS * 2u);
    assert(i >= 0 && hr.notes[i].y == HR_HIT_Y);
    assert(hr.misses == 4u); /* two complete intervening loops */
    tick(0u, 1u << 8, 0u);
    assert(hr.hits == 3u && hr.judge == 1u);

    /* A hit outside the good window is rejected, and an expired note is missed once. */
    render_to(loop + FS * 2u + 30u * BGM_EVENT_FRAMES + HR_GOOD_FRAMES + 1u);
    tick(0u, 0u, 600u);
    assert(hr.misses == 5u);
    tick(0u, 1u << 12, 0u);
    assert(hr.hits == 3u && hr.judge == 3u);
    assert(hr.misses == 5u);

    arcade_input_t home = {.down_btns = 1u << BTN_HOME};
    assert(hero_tick(&home) == 1 && bgm_enabled == 0u);
}

int main(void)
{
    test_mode(0u);
    test_mode(1u);
    puts("Synth Hero timing tests passed");
    return 0;
}
