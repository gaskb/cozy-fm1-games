/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include "outrun_bgm.h"
#include "arcade_drums_pcm.h"

/* Audio Engine v3:
 * - 7-voice YM2151-inspired polyphonic FM with 7 dynamic instrument patches (Program Change),
 *   4-stage ADSR envelopes, 3-op dual-modulator harmonics, feedback, Pitch Bend, and vibrato.
 * - 6-channel stereo 22.05 kHz -> 44.1 kHz interpolated 8-bit PCM drum engine
 *   (80s LinnDrum/SegaPCM kick, gated-reverb snare, clap, hi-hat with choke,
 *    crash cymbal, pitch-shifted low/high tom & conga, bandpass-filtered 808 cowbell).
 * - Stereo arcade delay in .pool + soft clipping.
 */

static const uint32_t INC_C9[12] = {
    815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
    1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};

static uint32_t note_inc(uint32_t note)
{
    if (note == 0u || note > 127u) return 0u;
    return INC_C9[note % 12u] >> (10u - note / 12u);
}

static int32_t fm_sine(uint32_t ph)
{
    int32_t x = (int32_t)ph >> 16, ax = x < 0 ? -x : x, y, ay;
    y = (x * (32768 - ax)) >> 13;
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;
    return y > 32767 ? 32767 : y < -32767 ? -32767 : y;
}

static int32_t soft_clip(int32_t x)
{
    if (x > 30000) return 30000 + ((x - 30000) >> 3);
    if (x < -30000) return -30000 + ((x + 30000) >> 3);
    return x;
}

/* ---- Arcade SFX channel (tone + pitch sweep + noise burst + FM chime) ---- */
#define SFX_MAX 8u
static struct {
    uint8_t notes[SFX_MAX];
    uint16_t dur_frames[SFX_MAX];
    int32_t sweep;     /* phase-inc delta per sample */
    uint8_t noise;     /* 0=pulse, 1=pulse+noise, 2=FM chime */
    uint8_t len;
} sfx_q;

static volatile uint32_t sfx_seq = 0;
static volatile uint32_t sfx_seen = 0;
static uint32_t sfx_idx = 0, sfx_rem = 0, sfx_ph = 0, sfx_inc = 0;
static int32_t sfx_amp = 0, sfx_gate = 0, sfx_sweep_cur = 0;
static uint8_t sfx_noise_cur = 0;

static void sfx_trigger_ex(const uint8_t *notes, uint8_t len, uint16_t ms_each, int32_t sweep, uint8_t noise)
{
    uint32_t i;
    uint16_t frames = (uint16_t)((uint32_t)ms_each * 44u);
    if (len > SFX_MAX) len = SFX_MAX;
    for (i = 0u; i < len; i++) {
        sfx_q.notes[i] = notes[i];
        sfx_q.dur_frames[i] = frames;
    }
    sfx_q.sweep = sweep;
    sfx_q.noise = noise;
    sfx_q.len = len;
    sfx_seq++;
}

static void sfx_trigger(const uint8_t *notes, uint8_t len, uint16_t ms_each)
{
    sfx_trigger_ex(notes, len, ms_each, 0, 0u);
}

static void sfx_blip(uint8_t note, uint16_t ms) { sfx_trigger_ex(&note, 1u, ms, 1800, 0u); }
static void sfx_eat(void)      { static const uint8_t n[2] = {84u, 91u}; sfx_trigger_ex(n, 2u, 42u, 1200, 0u); }
static void sfx_start(void)    { static const uint8_t n[3] = {72u, 76u, 79u}; sfx_trigger_ex(n, 3u, 58u, 0, 0u); }
static void sfx_gameover(void) { static const uint8_t n[4] = {64u, 62u, 60u, 55u}; sfx_trigger_ex(n, 4u, 125u, -900, 1u); }
static void sfx_line(void)     { static const uint8_t n[4] = {72u, 76u, 79u, 84u}; sfx_trigger_ex(n, 4u, 45u, 600, 0u); }
static void sfx_turn(void)     { static const uint8_t n[1] = {92u}; sfx_trigger_ex(n, 1u, 14u, 4000, 0u); }
static void sfx_paddle(void)   { static const uint8_t n[1] = {72u}; sfx_trigger_ex(n, 1u, 24u, 3200, 0u); }
static void sfx_brick(void)    { static const uint8_t n[1] = {84u}; sfx_trigger_ex(n, 1u, 28u, -3500, 0u); }
static void sfx_wall(void)     { static const uint8_t n[1] = {58u}; sfx_trigger_ex(n, 1u, 18u, -2200, 0u); }
static void sfx_crash(void)    { static const uint8_t n[3] = {48u, 43u, 38u}; sfx_trigger_ex(n, 3u, 72u, -2400, 1u); }
static void sfx_check(void)    { static const uint8_t n[4] = {76u, 79u, 83u, 88u}; sfx_trigger_ex(n, 4u, 52u, 400, 0u); }
static void sfx_tone(uint8_t note, uint16_t ms) { sfx_trigger_ex(&note, 1u, ms, 0, 2u); }
static void sfx_throw(void)    { static const uint8_t n[2] = {67u, 74u}; sfx_trigger_ex(n, 2u, 45u, 2200, 0u); }
static void sfx_boom(void)     { static const uint8_t n[3] = {45u, 40u, 34u}; sfx_trigger_ex(n, 3u, 95u, -3200, 1u); }
static void sfx_merge(uint8_t exp)
{
    static const uint8_t PENTA[12] = {60u, 62u, 64u, 67u, 69u, 72u, 74u, 76u, 79u, 81u, 84u, 88u};
    uint8_t n = PENTA[exp < 12u ? exp : 11u];
    sfx_trigger_ex(&n, 1u, 48u, 1500, 0u);
}

/* ---- Tetris Korobeiniki & Circus March BGM ---- */
typedef struct { uint8_t mel; uint8_t bass; uint8_t beats; } tet_step_t;

static const tet_step_t TETRIS_BGM[] = {
    {76, 40, 2}, {71, 52, 1}, {72, 40, 1}, {74, 52, 2}, {72, 40, 1}, {71, 52, 1},
    {69, 45, 2}, {69, 57, 1}, {72, 45, 1}, {76, 57, 2}, {74, 45, 1}, {72, 57, 1},
    {71, 44, 3}, {72, 56, 1}, {74, 44, 2}, {76, 56, 2},
    {72, 45, 2}, {69, 57, 2}, {69, 45, 2}, {0,  57, 2},
    {0,  50, 1}, {74, 50, 2}, {77, 62, 1}, {81, 50, 2}, {79, 62, 1}, {77, 50, 1},
    {76, 48, 3}, {72, 60, 1}, {76, 48, 2}, {74, 60, 1}, {72, 48, 1},
    {71, 44, 2}, {71, 56, 1}, {72, 44, 1}, {74, 40, 2}, {76, 52, 2},
    {72, 45, 2}, {69, 57, 2}, {69, 45, 2}, {0,  0,  2},
};
#define TETRIS_BGM_LEN (sizeof(TETRIS_BGM) / sizeof(TETRIS_BGM[0]))
#define BGM_EIGHTH_FRAMES (8200u)

static const tet_step_t CIRCUS_BGM[] = {
    {72, 48, 1}, {71, 48, 1}, {70, 55, 1}, {69, 55, 1}, {68, 48, 1}, {67, 48, 1}, {66, 55, 1}, {65, 55, 1},
    {64, 48, 2}, {67, 55, 2}, {72, 48, 2}, {76, 55, 2},
    {74, 50, 1}, {73, 50, 1}, {72, 55, 1}, {71, 55, 1}, {74, 50, 2}, {71, 55, 2},
    {67, 48, 2}, {72, 55, 2}, {76, 48, 2}, {0,  55, 2},
    {79, 48, 2}, {76, 55, 1}, {79, 48, 1}, {81, 53, 2}, {77, 48, 2},
    {74, 50, 2}, {71, 55, 1}, {74, 50, 1}, {76, 48, 2}, {72, 55, 2},
};
#define CIRCUS_BGM_LEN (sizeof(CIRCUS_BGM) / sizeof(CIRCUS_BGM[0]))

/* 0=off, 1=Tetris, 2=Magical Sound Shower, 3=Passing Breeze, 4=Splash Wave, 5=Circus */
static volatile uint8_t bgm_enabled = 0;
static volatile uint8_t bgm_paused = 0;
static volatile uint32_t bgm_gen = 0;
static volatile uint32_t bgm_seen_gen = 0;

#define BGM_EVENT_FRAMES (FS / 100u) /* MIDI delta unit: 10 ms */
typedef struct {
    const bgm_ev_t *events;
    uint32_t count;
} bgm_track_t;

static const bgm_track_t BGM_TRACKS[] = {
    { BGM_MAGICAL, BGM_MAGICAL_LEN },
    { BGM_BREEZE, BGM_BREEZE_LEN },
    { BGM_SPLASH, BGM_SPLASH_LEN }
};

/* The main loop sets the track and pre-roll at generation changes. The
 * audio interrupt owns the rendered clock, including pre-roll, and pauses it
 * with the sequencer. One block is the maximum clock reporting granularity. */
static const bgm_track_t *bgm_track;
static uint32_t bgm_preroll_frames, bgm_preroll_remaining;
static volatile uint32_t bgm_rendered_frames;

/* Tetris / Circus chiptune state */
static uint32_t tet_idx = 0, tet_rem = 0, tet_beat = 0;
static uint32_t tet_ph1 = 0, tet_inc1 = 0, tet_ph2 = 0, tet_inc2 = 0, tet_ph2m = 0;
static int32_t tet_env1 = 0, tet_env2 = 0, tet_mod2 = 0;

/* ---- Audio Engine v3: 7 YM2151-inspired FM Patches ---- */
typedef struct {
    int16_t gain;        /* base amplitude at vel=127 */
    int16_t atk;         /* attack ramp per sample */
    int16_t dec;         /* decay ramp per 8 samples */
    uint8_t sus_pct;     /* sustain level (0..255 of peak) */
    int16_t rel;         /* release ramp per sample */
    uint8_t m1_mul;      /* primary modulator ratio */
    uint8_t m2_mul;      /* secondary harmonic modulator ratio (0=off) */
    int16_t m1_init;     /* initial mod 1 index */
    int16_t m1_floor;    /* sustain mod 1 index */
    uint8_t m1_dec;      /* mod 1 decay per sample */
    int16_t m2_init;     /* initial mod 2 index */
    int16_t m2_floor;    /* sustain mod 2 index */
    uint8_t m2_dec;      /* mod 2 decay per sample */
    uint8_t fb_shift;    /* self-feedback right-shift (0=off, 2=strong, 3=warm, 4=soft) */
    uint8_t vib;         /* 1 = delayed expressive vibrato */
} fm_patch_t;

#define FM_NPATCHES 7u
static const fm_patch_t FM_PATCHES[FM_NPATCHES] = {
    /* 0: BRASS  - 1986 YM2151 OutRun brass swell + harmonic bite + vibrato */
    { 5900, 135,  2, 234, 22,  1, 2,  25500,  9200,  5,  13000, 3800,  6,  2, 1 },
    /* 1: LEAD   - Cutting YM2151 saw/polysynth lead */
    { 5400, 360,  3, 226, 24,  1, 3,  28500, 11800,  5,  11000, 4200,  6,  2, 1 },
    /* 2: BASS   - Punchy FM slap/synth bass with tight sub body */
    { 6600, 600,  7, 168, 34,  1, 2,  31000,  4600, 18,  11500, 1400, 15,  3, 0 },
    /* 3: PIANO  - Crisp percussive FM acoustic piano */
    { 5300, 720,  5,  54, 18,  1, 4,  23500,  3000, 11,  14500,  700, 20,  3, 0 },
    /* 4: EP     - Glossy DX7 / YM2151 Electric Piano / Rhodes (7:1 tine) */
    { 3900, 600,  3, 118, 13,  1, 7,  16500,  2500,  6,  11500,  450, 16,  0, 0 },
    /* 5: BELL   - Shimmering FM Vibraphone / Bell */
    { 3800, 700,  2,  38, 10,  3, 7,  18500,  2000,  8,  13500, 1100, 10,  0, 1 },
    /* 6: PAD    - Lush slow-attack warm synth strings / pad */
    { 3400,  60,  1, 245,  9,  1, 2,  11500,  6200,  3,   6200, 2800,  3,  4, 1 },
};

/* Voice-role level scaling (Q8, keeps chords & secondary voices balanced under Lead 1 & Bass) */
#define FM_NVOICES 7u
static const int16_t FM_ROLE_GAIN[FM_NVOICES] = { 256, 215, 256, 175, 175, 175, 195 };
static const int16_t FM_PAN_L[FM_NVOICES]     = { 235, 256, 256, 256, 215, 130, 170 };
static const int16_t FM_PAN_R[FM_NVOICES]     = { 256, 205, 256, 130, 215, 256, 256 };

enum { ENV_OFF = 0, ENV_ATK = 1, ENV_DEC = 2, ENV_REL = 3 };

static uint32_t or_ev_idx = 0, or_wait_frames = 0, vib_ph = 0;
static struct {
    uint32_t ph_c, ph_m1, ph_m2, inc, age;
    int32_t amp, peak, sus_lvl, mod1, mod2, prev_mod;
    uint8_t env_st, patch, bend;
} fm_v[FM_NVOICES];

/* ---- 6-Channel Stereo 8-bit PCM Drum Engine (22.05 kHz -> 44.1 kHz interpolated) ---- */
#define PCM_DRUM_CH 6u
static struct {
    const int8_t *pcm;
    uint32_t len_q8;  /* (len - 1) << 8 */
    uint32_t pos_q8;
    uint32_t inc_q8;  /* 128 = 0.5 sample/tick = 22050 Hz at 44100 Hz FS */
    int32_t gain;
    int16_t pan_l, pan_r;
} drm[PCM_DRUM_CH];

static uint32_t lfsr = 0xACE1u;

/* Stereo arcade delay buffer in .pool (8 KB -> zero .bss cost!) */
#define DLY_MASK 2047u
static int16_t dly_l[2048] POOL_STORAGE;
static int16_t dly_r[2048] POOL_STORAGE;
static uint32_t dly_pos = 0;

/* Allow the cross-fed delay and queued audio blocks to drain before flash erase. */
#define AUDIO_QUIET_FRAMES 22050u
static volatile uint32_t audio_quiet_frames;

static void trigger_pcm_drum(uint32_t slot, const int8_t *pcm, uint32_t len,
                             uint32_t inc_q8, int32_t gain, int16_t pan_l, int16_t pan_r)
{
    if (slot >= PCM_DRUM_CH || len < 2u) return;
    drm[slot].pcm = pcm;
    drm[slot].len_q8 = (len - 1u) << 8;
    drm[slot].pos_q8 = 0u;
    drm[slot].inc_q8 = inc_q8;
    drm[slot].gain = gain;
    drm[slot].pan_l = pan_l;
    drm[slot].pan_r = pan_r;
}

static void bgm_start(uint8_t song, const bgm_track_t *track, uint32_t preroll)
{
    fm1_irq_off();
    bgm_track = track;
    bgm_preroll_frames = preroll;
    bgm_paused = 0u;
    bgm_enabled = song;
    bgm_gen++;
    fm1_irq_on();
}

static void bgm_set(uint8_t song)
{
    const bgm_track_t *track = (song >= 2u && song <= 4u) ? &BGM_TRACKS[song - 2u] : 0;
    bgm_start(song, track, 0u);
}

static void bgm_set_paused(uint8_t paused)
{
    bgm_paused = paused;
}

static uint32_t bgm_clock(void)
{
    return bgm_gen == bgm_seen_gen ? bgm_rendered_frames : 0u;
}

static int arcade_audio_silent(void)
{
    return bgm_gen == bgm_seen_gen && sfx_seq == sfx_seen &&
           (bgm_enabled == 0u || bgm_paused) && audio_quiet_frames >= AUDIO_QUIET_FRAMES;
}

static void reset_bgm_state(void)
{
    static const uint8_t DEF_PATCH[FM_NVOICES] = {0u, 1u, 2u, 4u, 4u, 4u, 5u};
    uint32_t v;
    tet_idx = 0u; tet_rem = 0u; tet_beat = 0u;
    or_ev_idx = 0u; or_wait_frames = 0u;
    for (v = 0u; v < FM_NVOICES; v++) {
        fm_v[v].env_st = ENV_OFF;
        fm_v[v].amp = 0; fm_v[v].peak = 0; fm_v[v].sus_lvl = 0;
        fm_v[v].mod1 = 0; fm_v[v].mod2 = 0; fm_v[v].prev_mod = 0;
        fm_v[v].age = 0u;
        fm_v[v].patch = DEF_PATCH[v];
        fm_v[v].bend = 128u;
    }
    for (v = 0u; v < PCM_DRUM_CH; v++) {
        drm[v].pcm = 0;
    }
}

static void trigger_or_event(const bgm_ev_t *ev)
{
    uint8_t ch = ev->ch;
    if (ch < FM_NVOICES) {
        if (ev->note == 0u || ev->vel == 0u) {
            if (fm_v[ch].env_st != ENV_OFF) fm_v[ch].env_st = ENV_REL;
        } else {
            const fm_patch_t *pt = &FM_PATCHES[fm_v[ch].patch < FM_NPATCHES ? fm_v[ch].patch : 0u];
            uint32_t inc = note_inc(ev->note);
            int32_t g;
            if (ch == 1u || fm_v[ch].patch == 6u) inc += inc >> 10; /* warm stereo detune */
            g = (((int32_t)pt->gain * (int32_t)FM_ROLE_GAIN[ch]) >> 8);
            g = (g * (int32_t)ev->vel) >> 7;
            fm_v[ch].inc = inc;
            fm_v[ch].peak = g;
            fm_v[ch].sus_lvl = (g * (int32_t)pt->sus_pct) >> 8;
            fm_v[ch].env_st = ENV_ATK;
            fm_v[ch].mod1 = pt->m1_init;
            fm_v[ch].mod2 = pt->m2_init;
            fm_v[ch].age = 0u;
        }
    } else if (ch == 7u) {
        int32_t vscale = (ev->vel > 20u) ? (int32_t)ev->vel : 64;
        if (ev->note == 1u) {        /* Kick */
            trigger_pcm_drum(0u, PCM_KICK, PCM_KICK_LEN, 128u, (7800 * vscale) >> 7, 256, 256);
        } else if (ev->note == 2u) { /* 80s Gated-Reverb Snare */
            trigger_pcm_drum(1u, PCM_SNARE, PCM_SNARE_LEN, 128u, (6400 * vscale) >> 7, 256, 256);
        } else if (ev->note == 7u) { /* Arcade Handclap / Rimshot */
            trigger_pcm_drum(1u, PCM_CLAP, PCM_CLAP_LEN, 128u, (5200 * vscale) >> 7, 225, 256);
        } else if (ev->note == 3u) { /* Closed Hat / Shaker (chokes Open Hat on slot 2!) */
            trigger_pcm_drum(2u, PCM_CHAT, PCM_CHAT_LEN, 128u, (2900 * vscale) >> 7, 175, 256);
        } else if (ev->note == 4u) { /* Open Hat */
            trigger_pcm_drum(2u, PCM_OHAT, PCM_OHAT_LEN, 128u, (3300 * vscale) >> 7, 175, 256);
        } else if (ev->note == 8u) { /* Crash / Ride Cymbal */
            trigger_pcm_drum(3u, PCM_CRASH, PCM_CRASH_LEN, 128u, (3700 * vscale) >> 7, 256, 185);
        } else if (ev->note == 5u) { /* Low / Mid Tom */
            trigger_pcm_drum(4u, PCM_TOM, PCM_TOM_LEN, 104u, (4900 * vscale) >> 7, 256, 175);
        } else if (ev->note == 9u) { /* High Tom / Conga */
            trigger_pcm_drum(4u, PCM_TOM, PCM_TOM_LEN, 168u, (4600 * vscale) >> 7, 175, 256);
        } else if (ev->note == 6u) { /* Bandpass 808 Cowbell / Clave */
            trigger_pcm_drum(5u, PCM_COWBELL, PCM_COWBELL_LEN, 128u, (4000 * vscale) >> 7, 190, 256);
        }
    } else if (ch == 8u) {
        /* Patch Change */
        if (ev->note < FM_NVOICES && ev->vel < FM_NPATCHES) {
            fm_v[ev->note].patch = ev->vel;
        }
    } else if (ch == 9u) {
        /* Pitch Bend (0..255, 128=center) */
        if (ev->note < FM_NVOICES) {
            fm_v[ev->note].bend = ev->vel;
        }
    }
}

static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t i, d;
    int source_active;
    uint32_t preroll = 0u;
    uint32_t seq = sfx_seq;
    uint32_t gen = bgm_gen;
    int32_t music_gain = prefs_music_gain, sfx_gain = prefs_sfx_gain;

    if (gen != bgm_seen_gen) {
        reset_bgm_state();
        bgm_preroll_remaining = bgm_preroll_frames;
        bgm_rendered_frames = 0u;
        bgm_seen_gen = gen;
    }

    if (seq != sfx_seen) {
        sfx_seen = seq;
        sfx_idx = 0u;
        sfx_sweep_cur = sfx_q.sweep;
        sfx_noise_cur = sfx_q.noise;
        if (sfx_q.len > 0u) {
            sfx_inc = note_inc(sfx_q.notes[0]);
            sfx_rem = sfx_q.dur_frames[0];
            sfx_gate = 7800;
        }
    }

    source_active = (bgm_enabled != 0u && !bgm_paused) || sfx_rem != 0u || sfx_amp != 0;
    if (!bgm_paused) {
        for (d = 0u; d < PCM_DRUM_CH; d++)
            if (drm[d].pcm) source_active = 1;
    }
    if (source_active) audio_quiet_frames = 0u;
    if (!bgm_paused && bgm_enabled != 0u) {
        preroll = bgm_preroll_remaining < n ? bgm_preroll_remaining : n;
        bgm_preroll_remaining -= preroll;
    }

    for (i = 0u; i < n; i++) {
        int32_t mix_l = 0, mix_r = 0, effect = 0;
        int32_t nz_raw;
        /* Shared LFSR noise for explosion SFX */
        lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u);
        nz_raw = (int32_t)((lfsr & 0xFFu) << 7) - 16384;

        /* 1. Arcade SFX channel */
        if (sfx_rem > 0u) {
            sfx_rem--;
            if (sfx_sweep_cur != 0) {
                int32_t ni = (int32_t)sfx_inc + sfx_sweep_cur;
                if (ni > 2000000) sfx_inc = (uint32_t)ni;
            }
            if (sfx_rem == 0u) {
                sfx_idx++;
                if (sfx_idx < sfx_q.len) {
                    sfx_inc = note_inc(sfx_q.notes[sfx_idx]);
                    sfx_rem = sfx_q.dur_frames[sfx_idx];
                    sfx_gate = 7800;
                } else {
                    sfx_gate = 0;
                }
            }
        } else {
            sfx_gate = 0;
        }
        if (sfx_amp < sfx_gate) { sfx_amp += 128; if (sfx_amp > sfx_gate) sfx_amp = sfx_gate; }
        else if (sfx_amp > sfx_gate) { sfx_amp -= 26; if (sfx_amp < sfx_gate) sfx_amp = sfx_gate; }
        if (sfx_amp > 0 && sfx_inc > 0u) {
            int32_t s_out;
            sfx_ph += sfx_inc;
            if (sfx_noise_cur == 2u) {
                int32_t fm_m = (fm_sine(sfx_ph << 1) * 9500) >> 15;
                s_out = fm_sine(sfx_ph + ((uint32_t)fm_m << 16));
            } else {
                s_out = (sfx_ph < 0x55555555u) ? 20000 : -20000;
                if (sfx_noise_cur == 1u) s_out = (s_out >> 1) + (nz_raw >> 1);
            }
            s_out = (s_out * sfx_amp) >> 15;
            effect = (s_out * sfx_gain) >> 8;
        }

        /* 2. BGM channel */
        if (!bgm_paused && i >= preroll && (bgm_enabled == 1u || bgm_enabled == 5u)) {
            /* Tetris / Circus: warm pulse lead + punchy FM bass + crisp PCM kick/hat */
            const tet_step_t *tbl = (bgm_enabled == 5u) ? CIRCUS_BGM : TETRIS_BGM;
            uint32_t tlen = (bgm_enabled == 5u) ? CIRCUS_BGM_LEN : TETRIS_BGM_LEN;
            uint32_t unit = (bgm_enabled == 5u) ? 6400u : BGM_EIGHTH_FRAMES;
            if (tet_rem == 0u) {
                const tet_step_t *st;
                if (tet_idx >= tlen) tet_idx = 0u;
                st = &tbl[tet_idx];
                tet_inc1 = note_inc(st->mel);
                tet_inc2 = note_inc(st->bass);
                tet_rem = (uint32_t)st->beats * unit;
                tet_env1 = st->mel ? 4200 : 0;
                tet_env2 = st->bass ? 3600 : 0;
                tet_mod2 = st->bass ? 18000 : 0;
                if ((tet_beat & 1u) == 0u) {
                    trigger_pcm_drum(0u, PCM_KICK, PCM_KICK_LEN, 128u, 2600, 256, 256);
                } else {
                    trigger_pcm_drum(2u, PCM_CHAT, PCM_CHAT_LEN, 128u, 1100, 185, 256);
                }
                tet_beat++;
                tet_idx = (tet_idx + 1u) % tlen;
            }
            tet_rem--;
            if (tet_rem < 500u) {
                tet_env1 = (tet_env1 * 31) >> 5;
                tet_env2 = (tet_env2 * 31) >> 5;
            }
            if (tet_inc1 && tet_env1 > 0) {
                uint32_t duty = 0x38000000u + ((vib_ph >> 5) & 0x0FFFFFFFu);
                int32_t sq1 = (tet_ph1 < duty) ? 20000 : -20000;
                int32_t out1;
                tet_ph1 += tet_inc1;
                out1 = (sq1 * tet_env1) >> 15;
                mix_l += out1;
                mix_r += (out1 * 230) >> 8;
            }
            if (tet_inc2 && tet_env2 > 0) {
                int32_t mod, car, out2;
                tet_ph2 += tet_inc2;
                tet_ph2m += tet_inc2;
                if (tet_mod2 > 2200) tet_mod2 -= 6;
                mod = (fm_sine(tet_ph2m) * tet_mod2) >> 15;
                car = fm_sine(tet_ph2 + ((uint32_t)mod << 16));
                out2 = (car * tet_env2) >> 15;
                mix_l += out2;
                mix_r += out2;
            }
            vib_ph += 520000u;
        } else if (!bgm_paused && i >= preroll && bgm_track) {
            /* OutRun Audio Engine v3: 7-voice dynamic-patch YM2151-inspired FM */
            const bgm_ev_t *stream = bgm_track->events;
            uint32_t slen = bgm_track->count;
            uint32_t v;
            int32_t vib_val;

            while (or_wait_frames == 0u) {
                const bgm_ev_t *ev = &stream[or_ev_idx];
                if (ev->dt > 0u) {
                    or_wait_frames = (uint32_t)ev->dt * BGM_EVENT_FRAMES;
                    break;
                }
                trigger_or_event(ev);
                or_ev_idx++;
                if (or_ev_idx >= slen) or_ev_idx = 0u;
            }
            if (or_wait_frames > 0u) {
                or_wait_frames--;
                if (or_wait_frames == 0u) {
                    const bgm_ev_t *ev = &stream[or_ev_idx];
                    trigger_or_event(ev);
                    or_ev_idx++;
                    if (or_ev_idx >= slen) or_ev_idx = 0u;
                }
            }

            vib_ph += 535000u;
            vib_val = fm_sine(vib_ph);

            for (v = 0u; v < FM_NVOICES; v++) {
                const fm_patch_t *pt = &FM_PATCHES[fm_v[v].patch < FM_NPATCHES ? fm_v[v].patch : 0u];

                /* 4-stage ADSR amplitude envelope */
                if (fm_v[v].env_st == ENV_ATK) {
                    fm_v[v].amp += pt->atk;
                    if (fm_v[v].amp >= fm_v[v].peak) {
                        fm_v[v].amp = fm_v[v].peak;
                        fm_v[v].env_st = ENV_DEC;
                    }
                } else if (fm_v[v].env_st == ENV_DEC) {
                    if ((fm_v[v].age & 7u) == 0u && fm_v[v].amp > fm_v[v].sus_lvl) {
                        fm_v[v].amp -= pt->dec;
                        if (fm_v[v].amp < fm_v[v].sus_lvl) fm_v[v].amp = fm_v[v].sus_lvl;
                    }
                } else if (fm_v[v].env_st == ENV_REL) {
                    fm_v[v].amp -= pt->rel;
                    if (fm_v[v].amp <= 0) {
                        fm_v[v].amp = 0;
                        fm_v[v].env_st = ENV_OFF;
                    }
                }

                if (fm_v[v].amp > 0 && fm_v[v].inc > 0u) {
                    uint32_t c_inc = fm_v[v].inc;
                    int32_t fb = 0, mod_sum, car, s_out;

                    fm_v[v].age++;

                    /* Pitch Bend (+-2 semitones, Q12) */
                    if (fm_v[v].bend != 128u) {
                        int32_t bd = (int32_t)fm_v[v].bend - 128;
                        uint32_t mul = (uint32_t)(4096 + ((bd * 474) >> 7));
                        c_inc = (uint32_t)(((uint64_t)c_inc * mul) >> 12);
                    }

                    /* Expressive delayed vibrato after ~165ms on Brass/Lead/Bell/Pad */
                    if (pt->vib && fm_v[v].age > 7200u) {
                        int32_t depth = (int32_t)(c_inc >> 11);
                        c_inc = (uint32_t)((int32_t)c_inc + ((vib_val * depth) >> 15));
                    }

                    /* Modulator 1 (with optional self-feedback) */
                    if (pt->fb_shift) fb = fm_v[v].prev_mod >> pt->fb_shift;
                    if (fm_v[v].mod1 > pt->m1_floor) fm_v[v].mod1 -= pt->m1_dec;
                    fm_v[v].ph_m1 += c_inc * (uint32_t)pt->m1_mul;
                    mod_sum = (fm_sine(fm_v[v].ph_m1 + ((uint32_t)fb << 16)) * fm_v[v].mod1) >> 15;
                    fm_v[v].prev_mod = mod_sum;

                    /* Modulator 2 (3-op harmonic color: piano hammer / DX7 tine / brass edge) */
                    if (pt->m2_mul && fm_v[v].mod2 > 0) {
                        if (fm_v[v].mod2 > pt->m2_floor) fm_v[v].mod2 -= pt->m2_dec;
                        fm_v[v].ph_m2 += c_inc * (uint32_t)pt->m2_mul;
                        mod_sum += (fm_sine(fm_v[v].ph_m2) * fm_v[v].mod2) >> 15;
                    }

                    fm_v[v].ph_c += c_inc;
                    car = fm_sine(fm_v[v].ph_c + ((uint32_t)mod_sum << 16));
                    s_out = (car * fm_v[v].amp) >> 15;

                    mix_l += (s_out * FM_PAN_L[v]) >> 8;
                    mix_r += (s_out * FM_PAN_R[v]) >> 8;
                }
            }
        }

        /* 3. 6-Channel Stereo Interpolated 8-bit PCM Drum Engine */
        if (!bgm_paused && i >= preroll) {
            for (d = 0u; d < PCM_DRUM_CH; d++) {
                if (drm[d].pcm) {
                    uint32_t idx = drm[d].pos_q8 >> 8;
                    int32_t frac = (int32_t)(drm[d].pos_q8 & 0xFFu);
                    int32_t s0 = drm[d].pcm[idx];
                    int32_t s1 = drm[d].pcm[idx + 1u];
                    int32_t smp = (s0 << 8) + (s1 - s0) * frac; /* Q15-ish (-32256..32256) */
                    int32_t out_d = (smp * drm[d].gain) >> 15;
                    mix_l += (out_d * drm[d].pan_l) >> 8;
                    mix_r += (out_d * drm[d].pan_r) >> 8;
                    drm[d].pos_q8 += drm[d].inc_q8;
                    if (drm[d].pos_q8 >= drm[d].len_q8) drm[d].pcm = 0;
                }
            }
        }

        /* Keep music and effects independent up to the shared delay. Muting
         * music changes the mix, not the sequencer clock (Synth Hero). */
        mix_l = ((mix_l * music_gain) >> 8) + effect;
        mix_r = ((mix_r * music_gain) >> 8) + effect;

        /* 4. Stereo arcade delay (36ms L / 46ms R cross-fed at ~18%) */
        {
            int32_t wl = dly_l[(dly_pos - 1600u) & DLY_MASK];
            int32_t wr = dly_r[(dly_pos - 2030u) & DLY_MASK];
            int32_t out_l = mix_l + ((wr * 48) >> 8);
            int32_t out_r = mix_r + ((wl * 48) >> 8);
            dly_l[dly_pos] = (int16_t)soft_clip(mix_l + ((wr * 36) >> 8));
            dly_r[dly_pos] = (int16_t)soft_clip(mix_r + ((wl * 36) >> 8));
            dly_pos = (dly_pos + 1u) & DLY_MASK;
            out[2u * i] += soft_clip(out_l);
            out[2u * i + 1u] += soft_clip(out_r);
        }
    }
    if (!bgm_paused && bgm_enabled != 0u) bgm_rendered_frames += n;
    if (!source_active && audio_quiet_frames < AUDIO_QUIET_FRAMES)
        audio_quiet_frames += n;
}
