/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include "outrun_bgm.h"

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

/* ---- Arcade SFX channel (tone + pitch sweep + noise burst) ---- */
#define SFX_MAX 8u
static struct {
    uint8_t notes[SFX_MAX];
    uint16_t dur_frames[SFX_MAX];
    int32_t sweep;     /* phase-inc delta per sample */
    uint8_t noise;     /* 1 = add filtered noise burst (explosions/crashes) */
    uint8_t len;
} sfx_q;

static volatile uint32_t sfx_seq = 0;
static uint32_t sfx_seen = 0, sfx_idx = 0, sfx_rem = 0, sfx_ph = 0, sfx_inc = 0;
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
static uint32_t bgm_seen_gen = 0;

/* Tetris / Circus chiptune state */
static uint32_t tet_idx = 0, tet_rem = 0, tet_beat = 0;
static uint32_t tet_ph1 = 0, tet_inc1 = 0, tet_ph2 = 0, tet_inc2 = 0, tet_ph2m = 0;
static int32_t tet_env1 = 0, tet_env2 = 0, tet_mod2 = 0;

/* 7-voice YM2151-inspired FM synth + 5-kit drums for OutRun */
#define FM_NVOICES 7u
static uint32_t or_ev_idx = 0, or_wait_frames = 0, vib_ph = 0;
static struct {
    uint32_t ph_c, ph_m, inc, age;
    int32_t amp, gate, mod_env, prev_mod;
} fm_v[FM_NVOICES];

/* Stereo pan per voice (0..256) */
static const int16_t FM_PAN_L[FM_NVOICES] = {235, 256, 256, 256, 220, 135, 175};
static const int16_t FM_PAN_R[FM_NVOICES] = {256, 210, 256, 135, 220, 256, 256};

/* 6-kit drum synth state */
static uint32_t kick_ph = 0, kick_inc = 0, kick_rem = 0;
static int32_t kick_amp = 0;
static uint32_t snr_ph = 0, snr_rem = 0;
static int32_t snr_amp = 0, snr_body = 0;
static uint32_t hat_rem = 0, ohat_rem = 0;
static int32_t hat_amp = 0, ohat_amp = 0;
static uint32_t tom_ph = 0, tom_inc = 0, tom_rem = 0;
static int32_t tom_amp = 0;
static uint32_t cow_ph1 = 0, cow_ph2 = 0, cow_rem = 0;
static int32_t cow_amp = 0;

static uint32_t lfsr = 0xACE1u;
static int32_t nz_prev = 0;

/* Compact stereo delay buffer (8 KB total -> crisp arcade stereo width) */
#define DLY_MASK 2047u
static int16_t dly_l[2048], dly_r[2048];
static uint32_t dly_pos = 0;

static void bgm_set(uint8_t song)
{
    bgm_paused = 0u;
    bgm_enabled = song;
    bgm_gen++;
}

static void bgm_set_paused(uint8_t paused)
{
    bgm_paused = paused;
}

static int arcade_audio_silent(void)
{
    return (bgm_enabled == 0u || bgm_paused) && sfx_seq == sfx_seen && sfx_rem == 0u && sfx_amp == 0 &&
           kick_rem == 0u && snr_rem == 0u && hat_rem == 0u && ohat_rem == 0u && tom_rem == 0u && cow_rem == 0u;
}

static void reset_bgm_state(void)
{
    uint32_t v;
    tet_idx = 0u; tet_rem = 0u; tet_beat = 0u;
    or_ev_idx = 0u; or_wait_frames = 0u;
    for (v = 0u; v < FM_NVOICES; v++) {
        fm_v[v].gate = 0; fm_v[v].amp = 0; fm_v[v].mod_env = 0;
        fm_v[v].prev_mod = 0; fm_v[v].age = 0u;
    }
    kick_rem = 0u; kick_amp = 0;
    snr_rem = 0u; snr_amp = 0; snr_body = 0;
    hat_rem = 0u; hat_amp = 0;
    ohat_rem = 0u; ohat_amp = 0;
    tom_rem = 0u; tom_amp = 0;
    cow_rem = 0u; cow_amp = 0;
}

static void trigger_or_event(const bgm_ev_t *ev)
{
    uint8_t ch = ev->ch;
    if (ch < FM_NVOICES) {
        if (ev->note == 0u || ev->vel == 0u) {
            fm_v[ch].gate = 0;
        } else {
            static const int32_t BASE_G[FM_NVOICES]   = {4400, 3100, 5200, 2100, 2100, 2100, 2200};
            static const int32_t INIT_MOD[FM_NVOICES] = {24000, 17500, 31000, 18500, 18500, 18500, 16000};
            uint32_t inc = note_inc(ev->note);
            if (ch == 1u) inc += inc >> 10; /* subtle warm detune on Lead 2 */
            fm_v[ch].inc = inc;
            fm_v[ch].gate = (BASE_G[ch] * (int32_t)ev->vel) >> 7;
            fm_v[ch].mod_env = INIT_MOD[ch];
            fm_v[ch].age = 0u;
        }
    } else if (ch == 7u) {
        int32_t vscale = (ev->vel > 24u) ? (int32_t)ev->vel : 64;
        if (ev->note == 1u) {        /* Kick: punchy pitch drop 210->50 Hz */
            kick_ph = 0u;
            kick_inc = 20500000u;
            kick_rem = 3600u;
            kick_amp = (8200 * vscale) >> 7;
        } else if (ev->note == 2u) { /* Snare: 185Hz body + crisp noise wires */
            snr_ph = 0u;
            snr_rem = 3400u;
            snr_amp = (5600 * vscale) >> 7;
            snr_body = (4400 * vscale) >> 7;
        } else if (ev->note == 3u) { /* Closed Hi-Hat */
            hat_rem = 1100u;
            hat_amp = (2600 * vscale) >> 7;
        } else if (ev->note == 4u) { /* Open Hat / Crash */
            ohat_rem = 7200u;
            ohat_amp = (2800 * vscale) >> 7;
        } else if (ev->note == 5u) { /* Tom / Conga */
            tom_ph = 0u;
            tom_inc = 25000000u;
            tom_rem = 3800u;
            tom_amp = (4600 * vscale) >> 7;
        } else if (ev->note == 6u) { /* 808-style Cowbell / Clave (540Hz + 800Hz) */
            cow_ph1 = 0u;
            cow_ph2 = 0u;
            cow_rem = 2800u;
            cow_amp = (3800 * vscale) >> 7;
        }
    }
}

static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t i;
    uint32_t seq = sfx_seq;
    uint32_t gen = bgm_gen;

    if (gen != bgm_seen_gen) {
        bgm_seen_gen = gen;
        reset_bgm_state();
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

    for (i = 0u; i < n; i++) {
        int32_t mix_l = 0, mix_r = 0;
        int32_t nz_raw, nz_hp;

        /* Shared LFSR + 1st-order high-pass noise for crisp hats/snare/SFX */
        lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u);
        nz_raw = (int32_t)((lfsr & 0xFFu) << 7) - 16384;
        nz_hp = nz_raw - nz_prev;
        nz_prev = nz_raw;

        /* 1. Arcade SFX channel (tone + pitch sweep + optional explosion noise) */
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
            mix_l += s_out;
            mix_r += s_out;
        }

        /* 2. BGM channel */
        if (!bgm_paused && (bgm_enabled == 1u || bgm_enabled == 5u)) {
            /* Tetris / Circus: warm pulse lead + punchy FM bass + soft rhythm pulse */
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
                /* Soft rhythmic kick/hat pulse */
                if ((tet_beat & 1u) == 0u) {
                    kick_ph = 0u; kick_inc = 18000000u; kick_rem = 2400u; kick_amp = 3200;
                } else {
                    hat_rem = 750u; hat_amp = 1300;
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
        } else if (!bgm_paused && bgm_enabled >= 2u) {
            /* OutRun 7-voice YM2151-inspired polyphonic FM + 5-kit drums */
            const bgm_ev_t *stream = (bgm_enabled == 2u) ? BGM_MAGICAL :
                                     (bgm_enabled == 3u) ? BGM_BREEZE : BGM_SPLASH;
            uint32_t slen = (bgm_enabled == 2u) ? BGM_MAGICAL_LEN :
                            (bgm_enabled == 3u) ? BGM_BREEZE_LEN : BGM_SPLASH_LEN;
            uint32_t v;
            int32_t vib_val;

            while (or_wait_frames == 0u) {
                const bgm_ev_t *ev = &stream[or_ev_idx];
                if (ev->dt > 0u) {
                    or_wait_frames = (uint32_t)ev->dt * 441u;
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

            /* ~5.5 Hz global vibrato LFO for expressive sustained leads */
            vib_ph += 535000u;
            vib_val = fm_sine(vib_ph);

            for (v = 0u; v < FM_NVOICES; v++) {
                /* Per-instrument envelope rates */
                int32_t atk = (v <= 2u) ? 160 : 120;
                int32_t rel = (v >= 3u) ? 6 : (v == 2u) ? 24 : 16;

                if (fm_v[v].amp < fm_v[v].gate) {
                    fm_v[v].amp += atk;
                    if (fm_v[v].amp > fm_v[v].gate) fm_v[v].amp = fm_v[v].gate;
                } else if (fm_v[v].amp > fm_v[v].gate) {
                    fm_v[v].amp -= rel;
                    if (fm_v[v].amp < fm_v[v].gate) fm_v[v].amp = fm_v[v].gate;
                }

                if (fm_v[v].amp > 0 && fm_v[v].inc > 0u) {
                    uint32_t c_inc = fm_v[v].inc;
                    uint32_t m_inc;
                    int32_t fb = 0, mod, car, s_out;

                    fm_v[v].age++;

                    /* Expressive delayed vibrato on Lead 1 after ~180ms */
                    if (v == 0u && fm_v[v].age > 8000u) {
                        int32_t depth = (int32_t)(c_inc >> 11); /* subtle ~0.5% pitch vibrato */
                        c_inc = (uint32_t)((int32_t)c_inc + ((vib_val * depth) >> 15));
                    }

                    /* Per-instrument FM ratio, feedback, and modulation decay */
                    if (v == 0u) {          /* Lead 1: 1:1 brassy FM with feedback */
                        m_inc = c_inc;
                        fb = fm_v[v].prev_mod >> 2;
                        if (fm_v[v].mod_env > 7500) fm_v[v].mod_env -= 5;
                    } else if (v == 1u) {   /* Lead 2: 2:1 crisp synth */
                        m_inc = c_inc << 1;
                        if (fm_v[v].mod_env > 4500) fm_v[v].mod_env -= 5;
                    } else if (v == 2u) {   /* Slap Bass: 1:1 with fast punch decay */
                        m_inc = c_inc;
                        fb = fm_v[v].prev_mod >> 3;
                        if (fm_v[v].mod_env > 3800) fm_v[v].mod_env -= 16;
                    } else if (v <= 5u) {   /* 3-voice FM Electric Piano / Rhodes: 3:1 warm tine */
                        m_inc = c_inc * 3u;
                        if (fm_v[v].mod_env > 2400) fm_v[v].mod_env -= 7;
                    } else {                /* Bell / Vibraphone: 7:1 sparkle */
                        m_inc = c_inc * 7u;
                        if (fm_v[v].mod_env > 1200) fm_v[v].mod_env -= 9;
                    }

                    fm_v[v].ph_m += m_inc;
                    fm_v[v].ph_c += c_inc;
                    mod = (fm_sine(fm_v[v].ph_m + ((uint32_t)fb << 16)) * fm_v[v].mod_env) >> 15;
                    fm_v[v].prev_mod = mod;
                    car = fm_sine(fm_v[v].ph_c + ((uint32_t)mod << 16));
                    s_out = (car * fm_v[v].amp) >> 15;

                    mix_l += (s_out * FM_PAN_L[v]) >> 8;
                    mix_r += (s_out * FM_PAN_R[v]) >> 8;
                }
            }
        }

        /* 3. Shared 5-kit drum engine (used by OutRun & Tetris/Circus) */
        if (kick_rem > 0u) {
            int32_t k;
            kick_rem--;
            kick_ph += kick_inc;
            if (kick_inc > 4900000u) kick_inc -= 6200u;
            k = (fm_sine(kick_ph) * kick_amp) >> 15;
            if (kick_rem > 3450u) k += (nz_raw * (kick_amp >> 2)) >> 15; /* punchy beater click */
            mix_l += k; mix_r += k;
            if ((kick_rem & 3u) == 0u) kick_amp = (kick_amp * 252) >> 8;
        }
        if (snr_rem > 0u) {
            int32_t sb, sn;
            snr_rem--;
            snr_ph += 18000000u; /* ~185 Hz snare shell body */
            sb = (fm_sine(snr_ph) * snr_body) >> 15;
            sn = (nz_hp * snr_amp) >> 16;
            mix_l += sb + sn; mix_r += sb + sn;
            if ((snr_rem & 3u) == 0u) {
                snr_amp = (snr_amp * 249) >> 8;
                snr_body = (snr_body * 240) >> 8;
            }
        }
        if (hat_rem > 0u) {
            int32_t h = (nz_hp * hat_amp) >> 16;
            hat_rem--;
            mix_l += (h * 160) >> 8;
            mix_r += h;
            if ((hat_rem & 3u) == 0u) hat_amp = (hat_amp * 238) >> 8;
        }
        if (ohat_rem > 0u) {
            int32_t oh = (nz_hp * ohat_amp) >> 16;
            ohat_rem--;
            mix_l += oh;
            mix_r += (oh * 160) >> 8;
            if ((ohat_rem & 7u) == 0u) ohat_amp = (ohat_amp * 248) >> 8;
        }
        if (tom_rem > 0u) {
            int32_t tm;
            tom_rem--;
            tom_ph += tom_inc;
            if (tom_inc > 13000000u) tom_inc -= 3800u;
            tm = (fm_sine(tom_ph) * tom_amp) >> 15;
            mix_l += tm;
            mix_r += (tm * 185) >> 8;
            if ((tom_rem & 3u) == 0u) tom_amp = (tom_amp * 250) >> 8;
        }
        if (cow_rem > 0u) {
            int32_t cw;
            cow_rem--;
            cow_ph1 += 52594366u; /* 540 Hz */
            cow_ph2 += 77917580u; /* 800 Hz */
            cw = ((cow_ph1 < 0x80000000u) ? 11000 : -11000) +
                 ((cow_ph2 < 0x80000000u) ? 11000 : -11000);
            cw = (cw * cow_amp) >> 15;
            mix_l += (cw * 195) >> 8;
            mix_r += cw;
            if ((cow_rem & 3u) == 0u) cow_amp = (cow_amp * 246) >> 8;
        }

        /* 4. Subtle stereo arcade delay (36ms L / 46ms R cross-fed at ~18%) */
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
}
