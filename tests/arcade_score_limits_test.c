/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise each game's actual award path at the uint16_t record boundary. */
#include <assert.h>
#define DINGHY_HOST 1
#define main host_app_main
#include "../firmware/src/dinghy.c"
#undef main

#define NEAR_CAP (ARCADE_SCORE_MAX - 1u)
static const arcade_input_t idle_in = {0};

static void check_score(uint8_t gid, uint16_t score)
{
    assert(score == ARCADE_SCORE_MAX && save_data.hi[gid] == ARCADE_SCORE_MAX);
    assert(!arcade_record_hi(gid, NEAR_CAP));
    if (getenv("ARCADE_SCORE_SHOTS")) {
        char path[80];
        snprintf(path, sizeof path, "build/host/score-limit-%02u.ppm", gid);
        write_ppm_as(path);
    }
    printf("score cap: game id %u\n", gid);
}

static void test_helper_and_layout(void)
{
    char buf[10];
    assert(arcade_score_add(0u, 5u) == 5u);
    assert(arcade_score_add(NEAR_CAP, 1u) == ARCADE_SCORE_MAX);
    assert(arcade_score_add(NEAR_CAP, 200u) == ARCADE_SCORE_MAX);
    assert(arcade_score_add(ARCADE_SCORE_MAX, UINT32_MAX) == ARCADE_SCORE_MAX);
    assert(!arcade_record_hi(MAX_GAMES_SLOTS, ARCADE_SCORE_MAX));
    fmt_hi_label(buf, 9999u); assert(strcmp(buf, "HI 09999") == 0);
    fmt_hi_label(buf, 10000u); assert(strcmp(buf, "HI 10000") == 0);
    fmt_hi_label(buf, ARCADE_SCORE_MAX); assert(strcmp(buf, "HI 65535") == 0);
    assert(text_w(&FONT_S, "SCR 65535") + text_w(&FONT_S, "L3  HI 65535") + 12 < 240);
    assert(text_w(&FONT_S, "SCR 65535") < 96 && text_w(&FONT_S, "V1 L3 HI65535") < 132);
    assert(6 + text_w(&FONT_S, "RND 64") < 76);
    assert(76 + text_w(&FONT_S, "SCR 65535") < 234 - text_w(&FONT_S, "HI 65535"));
    assert(6 + text_w(&FONT_S, "SCR 65535") < 94);
    assert(94 + text_w(&FONT_S, "HI 65535") < 234 - text_w(&FONT_S, "BGM OFF"));
}

static void test_snake(void)
{
    snk_start(); snk.score = NEAR_CAP;
    snk.fx = snk.x[0] + 1u; snk.fy = snk.y[0]; snk_step();
    check_score(GID_SNAKE, snk.score);
}

static void test_tetris(void)
{
    tet_start(); tet.score = NEAR_CAP; tet.lines = NEAR_CAP;
    for (uint32_t x = 0u; x < TET_W; x++)
        if (x < 3u || x > 6u) tet.board[TET_H - 1u][x] = 2u;
    tet.piece = 0u; tet.rot = 0u; tet.px = 3; tet.py = TET_H - 2;
    tet_lock();
    assert(tet.lines == ARCADE_SCORE_MAX);
    check_score(GID_TETRIS, tet.score);
}

static void test_arkanoid(void)
{
    ark_start(); ark.score = NEAR_CAP; ark.stuck = 0u;
    ark.bx = (ARK_BRK_X0 + 2) * 256; ark.by = (ARK_BRK_Y0 + 2) * 256;
    ark.vx = 0; ark.vy = -256; ark_step(0u, 0u, 0);
    assert(!ark.bricks[0][0]);
    check_score(GID_ARKANOID, ark.score);
}

static void test_outrun(void)
{
    outrun_enter(); or_start(); orun.score = NEAR_CAP;
    orun.speed = 278; orun.pos = orun.next_cp - 1u; orun.cars[0].z = 400u;
    or_step(MASK_KEY_F, 0u, 0);
    assert(orun.next_cp == 1100u * 128u && orun.time_s == 60u);
    check_score(GID_OUTRUN, orun.score);
    orun.pos = orun.next_cp - 1u;
    or_step(MASK_KEY_F, 0u, 0);
    assert(orun.next_cp == 1600u * 128u && orun.time_s == 75u && orun.score == ARCADE_SCORE_MAX);
    /* Road position can wrap independently from the display score. */
    orun.pos = UINT32_MAX - 127u; orun.next_cp = 64u;
    or_step(MASK_KEY_F, 0u, 0);
    assert(orun.pos < 300u && orun.next_cp == 64u + 500u * 128u && orun.time_s == 90u);
    assert(orun.score == ARCADE_SCORE_MAX);
}

static const bgm_ev_t test_events[] = {{0u, 0u, 60u, 100u}, {100u, 0u, 0u, 0u}};
static const bgm_track_t test_track = {test_events, sizeof test_events / sizeof test_events[0]};
static void test_hero(void)
{
    hero_enter(); hr_start_track(&test_track); hr.score = NEAR_CAP; hr.combo = hr.hits = NEAR_CAP;
    hr_hit_lane(0u, HR_TRAVEL_FRAMES);
    assert(hr.combo == ARCADE_SCORE_MAX && hr.hits == ARCADE_SCORE_MAX);
    hr_draw_frame();
    check_score(GID_HERO, hr.score);
}

static void test_frogger(void)
{
    frg_start(); frg.score = NEAR_CAP;
    arcade_input_t hop = {.down_keys = MASK_KEY_UP};
    frogger_tick(&hop); /* record immediately, even before a draw tick */
    assert(save_data.hi[GID_FROGGER] == ARCADE_SCORE_MAX);
    frg.fx = 0; frg.fy = 0; fm1_ms += 35u;
    frogger_tick(&idle_in);
    assert(frg.goals[0]);
    check_score(GID_FROGGER, frg.score);
}

static void test_galaga(void)
{
    gal_start(); gal.score = NEAR_CAP;
    gal.shot[0].active = 1u; gal.shot[0].x = gal.form_x + gal.form_dir * 2 + 5; gal.shot[0].y = 43;
    fm1_ms += 30u; galaga_tick(&idle_in);
    assert(!gal.alien[0][0].alive);
    check_score(GID_GALAGA, gal.score);
}

static void test_pacman(void)
{
    pac_start(); pac.score = NEAR_CAP;
    pac.px = 0; pac.py = 9; pac.dir = pac.next_dir = 2u;
    pac.maze[9][PAC_W - 1u] = 2u; pac.dots_left = 1u;
    fm1_ms += 145u; pacman_tick(&idle_in);
    check_score(GID_PACMAN, pac.score);
}

static void test_dino(void)
{
    dino_start(); dino.score = NEAR_CAP; dino.dist_acc = NEAR_CAP * 16u + 15u;
    fm1_ms += 24u; dino_tick(&idle_in);
    check_score(GID_DINO, dino.score);
    uint8_t night = dino.night;
    dino.dist_acc = 65750u * 16u - 1u; fm1_ms += 24u; dino_tick(&idle_in);
    assert(dino.night != night && dino.score == ARCADE_SCORE_MAX && dino.speed == 9u);
}

static void test_flappy(void)
{
    flp_start(); flp.score = NEAR_CAP; flp.by = 110 * 256; flp.vy = 0;
    flp.pipe[0].x = FLP_BIRD_X - FLP_PIPE_W;
    fm1_ms += 24u; flappy_tick(&idle_in);
    assert(flp.pipe[0].passed);
    check_score(GID_FLAPPY, flp.score);
}

static void test_circus(void)
{
    crc_start(); crc.score = NEAR_CAP; crc.world_x = CRC_GOAL_X - 1; crc.y = crc.vy = 0;
    arcade_input_t move = {.held_keys = MASK_KEY_E};
    fm1_ms += 30u; circus_tick(&move);
    assert(crc.stage == 2u);
    check_score(GID_CIRCUS, crc.score);
}

static void test_ladybug(void)
{
    lb_start(); lb.score = NEAR_CAP; lb.px = 1; lb.py = 1; lb.dir = lb.next_dir = 0u;
    lb.map[1][2] = 2u;
    fm1_ms += 135u; ladybug_tick(&idle_in);
    assert(lb.map[1][2] == 0u);
    check_score(GID_LADYBUG, lb.score);
}

static void test_digdug(void)
{
    dd_start(); dd.score = NEAR_CAP; dd.px = 3; dd.py = 3; dd.dir = 0u;
    for (uint32_t i = 0u; i < DD_NENEM; i++) dd.en[i].alive = 0u;
    dd.en[0].alive = 1u; dd.en[0].inflate = 2u; dd.en[0].x = 4; dd.en[0].y = 3;
    dd_fire_pump(); dd_draw();
    assert(!dd.en[0].alive);
    check_score(GID_DIGDUG, dd.score);
}

static void test_gorillas(void)
{
    gorillas_enter(); gor_start_match(); gor.score = NEAR_CAP;
    gor.st = GOR_BOOM; gor.hit_who = 1u; gor.boom_max = gor.boom_r = 13u;
    fm1_ms += 36u; gorillas_tick(&idle_in);
    assert(gor.st == GOR_WIN);
    check_score(GID_GORILLAS, gor.score);
}

static void test_simon(void)
{
    simon_enter(); sim_start(); sim.score = NEAR_CAP;
    sim.st = SIM_INPUT; sim.seq_len = 1u; sim.inp_idx = 0u; sim.seq[0] = 0u;
    arcade_input_t key = {.down_keys = 1u << sim_key_id(0u)};
    simon_tick(&key);
    assert(sim.st == SIM_NICE);
    check_score(GID_SIMON, sim.score);
}

static void test_2048(void)
{
    g2048_start(); g2048.score = NEAR_CAP;
    memset(g2048.grid, 0, sizeof g2048.grid);
    g2048.grid[0][0] = g2048.grid[0][1] = 1u; g2048_move(0u);
    assert(g2048.grid[0][0] == 2u);
    check_score(GID_2048, g2048.score);
}

int main(void)
{
    arcade_load_scores(); prefs_load();
    test_helper_and_layout();
    test_snake(); test_tetris(); test_arkanoid(); test_outrun();
    test_hero(); test_frogger(); test_galaga(); test_pacman();
    test_dino(); test_flappy(); test_circus(); test_ladybug();
    test_digdug(); test_gorillas(); test_simon(); test_2048();
    puts("All 16 arcade score limits passed");
    return 0;
}
