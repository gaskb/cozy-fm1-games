/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Gas (gaskb) */
/* Host tests for OutRun progressive scenery interpolation, checkpoint phases, pause & reset. */
#include <assert.h>
#include <stdio.h>
#define DINGHY_HOST 1
#define main host_app_main
#include "../firmware/src/dinghy.c"
#undef main

static void save_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    uint32_t i;
    assert(f != NULL);
    fprintf(f, "P6\n240 240\n255\n");
    for (i = 0u; i < 240u * 240u; i++) {
        uint16_t c = fb[i];
        uint8_t rgb[3] = {
            (uint8_t)(((c >> 11) & 31u) * 255u / 31u),
            (uint8_t)(((c >> 5) & 63u) * 255u / 63u),
            (uint8_t)((c & 31u) * 255u / 31u)
        };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

int main(void)
{
    or_biome_t s0, smid, s1, s2, s3, s4, spause;
    arcade_input_t in;
    uint16_t sky_px0, grass_px0, sky_px2, grass_px2;

    outrun_enter();
    or_start();
    assert(orun.cp_count == 0u && orun.cp_start_pos == 0u);
    or_eval_scenery(&s0);
    assert(s0.sun_y == OR_BIOMES[0].sun_y);
    assert(s0.sky[0] == OR_BIOMES[0].sky[0]);
    assert(s0.grass_a == OR_BIOMES[0].grass_a);
    sky_px0 = fb[10u * 240u + 10u];
    grass_px0 = fb[150u * 240u + 4u];
    save_ppm("build/host/outrun-cp0.ppm");

    /* Halfway to CP 1: sun descends gradually and sky/grass interpolate smoothly */
    orun.pos = OR_CP_FIRST / 2u;
    or_eval_scenery(&smid);
    assert(smid.sun_y > OR_BIOMES[0].sun_y && smid.sun_y < OR_BIOMES[1].sun_y);
    assert(smid.sky[0] != OR_BIOMES[0].sky[0] && smid.sky[0] != OR_BIOMES[1].sky[0]);
    assert(smid.grass_a != OR_BIOMES[0].grass_a && smid.grass_a != OR_BIOMES[1].grass_a);

    /* Cross CP 1 via or_step() -> Golden Sunset */
    orun.pos = OR_CP_FIRST - 10u;
    orun.speed = 120;
    or_step(0u, 0u, 0);
    assert(orun.cp_count == 1u);
    or_eval_scenery(&s1);
    assert(s1.sun_y >= OR_BIOMES[1].sun_y);
    save_ppm("build/host/outrun-cp1.ppm");

    /* Pause must preserve scenery state exactly */
    memset(&in, 0, sizeof in);
    in.down_btns = 1u << BTN_PLAY;
    assert(outrun_tick(&in) == 0 && orun.st == OR_PAUSE);
    fm1_ms += 5000u;
    memset(&in, 0, sizeof in);
    assert(outrun_tick(&in) == 0 && orun.st == OR_PAUSE);
    or_eval_scenery(&spause);
    assert(memcmp(&spause, &s1, sizeof s1) == 0 && orun.cp_count == 1u);
    /* Resume */
    in.down_btns = 1u << BTN_PLAY;
    assert(outrun_tick(&in) == 0 && orun.st == OR_PLAY);

    /* Cross CP 2 -> Synthwave Dusk (lowest sun, distinct sky and grass pixels) */
    orun.pos = orun.next_cp - 10u;
    orun.speed = 120;
    or_step(0u, 0u, 0);
    assert(orun.cp_count == 2u);
    or_eval_scenery(&s2);
    assert(s2.sun_y > s1.sun_y);
    sky_px2 = fb[10u * 240u + 10u];
    grass_px2 = fb[150u * 240u + 4u];
    assert(sky_px2 != sky_px0 && grass_px2 != grass_px0);
    save_ppm("build/host/outrun-cp2.ppm");

    /* Cross CP 3 -> Desert Dawn, CP 4 -> smooth cycle back to Coastal Afternoon */
    orun.pos = orun.next_cp - 10u;
    orun.speed = 120;
    or_step(0u, 0u, 0);
    assert(orun.cp_count == 3u);
    or_eval_scenery(&s3);
    save_ppm("build/host/outrun-cp3.ppm");

    orun.pos = orun.next_cp - 10u;
    orun.speed = 120;
    or_step(0u, 0u, 0);
    assert(orun.cp_count == 4u);
    or_eval_scenery(&s4);
    assert(s4.sun_y < s2.sun_y);

    /* Long play (10 checkpoints) stays well-defined and restart resets to phase 0 */
    {
        uint32_t k;
        for (k = 0u; k < 6u; k++) {
            orun.pos = orun.next_cp - 10u;
            orun.speed = 120;
            or_step(0u, 0u, 0);
        }
        assert(orun.cp_count == 10u);
    }
    or_start();
    assert(orun.cp_count == 0u && orun.cp_start_pos == 0u);
    or_eval_scenery(&s0);
    assert(s0.sun_y == OR_BIOMES[0].sun_y && s0.sky[0] == OR_BIOMES[0].sky[0]);

    printf("OutRun progressive scenery tests passed (BOARD_SMK37=%d)\n", BOARD_SMK37);
    return 0;
}
