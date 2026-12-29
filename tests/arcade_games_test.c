/* SPDX-License-Identifier: GPL-3.0-only */
/* Deterministic gameplay regressions through the production input dispatcher.
 * Fixtures place game state just before interactions; no physical input is required. */
#include <assert.h>
#define DINGHY_HOST 1
#define main host_app_main
#include "../firmware/src/dinghy.c"
#undef main

static const uint8_t *const states[] = {
    [GID_SNAKE] = &snk.st, [GID_TETRIS] = &tet.st, [GID_ARKANOID] = &ark.st,
    [GID_OUTRUN] = &orun.st, [GID_HERO] = &hr.st, [GID_FROGGER] = &frg.st,
    [GID_GALAGA] = &gal.st, [GID_PACMAN] = &pac.st, [GID_DINO] = &dino.st,
    [GID_FLAPPY] = &flp.st, [GID_CIRCUS] = &crc.st, [GID_LADYBUG] = &lb.st,
    [GID_DIGDUG] = &dd.st, [GID_GORILLAS] = &gor.st, [GID_SIMON] = &sim.st,
    [GID_2048] = &g2048.st
};

static void dispatch(arcade_input_t input, uint32_t elapsed)
{
    fm1_ms += elapsed;
    arcade_dispatch_input(&input);
}

static void press(uint32_t button, uint32_t elapsed)
{
    dispatch((arcade_input_t){.down_btns = 1u << button}, elapsed);
}

static void key(uint32_t mask, uint32_t elapsed)
{
    dispatch((arcade_input_t){.down_keys = mask, .held_keys = mask}, elapsed);
}

static void idle(uint32_t elapsed)
{
    dispatch((arcade_input_t){0}, elapsed);
}

static void select_all(void)
{
    while (menu_cat != CAT_ALL) press(BTN_OCT_UP, 0u);
}

static void open_game(uint8_t id)
{
    uint32_t i;
    if (active_game >= 0) press(BTN_HOME, 0u);
    select_all();
    for (i = 0u; i < NUM_GAMES; i++) if (GAMES[i].id == id) break;
    assert(i < NUM_GAMES);
    dispatch((arcade_input_t){.turn = (int32_t)i - menu_sel[CAT_ALL]}, 0u);
    press(BTN_PLAY, 0u);
    assert(active_game == (int8_t)i && *states[id] == 0u);
}

static void start_game(uint8_t id)
{
    open_game(id);
    press(BTN_PLAY, 0u);
    assert(*states[id] == 1u);
}

static void test_menu_and_launches(void)
{
    static const uint8_t count_by_cat[] = {16u, 7u, 4u, 2u, 3u};
    uint8_t list[MAX_GAMES_SLOTS];
    uint32_t cat, i, seen = 0u;

    arcade_load_scores();
    draw_menu();
    assert(NUM_GAMES == 16u && menu_cat == CAT_ALL);
    for (cat = 0u; cat < NUM_CATS; cat++) {
        uint32_t n = menu_build_list(menu_cat, list);
        assert(menu_cat == cat && n == count_by_cat[cat]);
        for (i = 0u; i < n; i++) {
            assert(list[i] < NUM_GAMES);
            assert(cat == CAT_ALL || GAMES[list[i]].cat == cat);
            if (cat == CAT_ALL) {
                assert(GAMES[list[i]].id < sizeof states / sizeof states[0]);
                assert(!(seen & (1u << GAMES[list[i]].id)));
                seen |= 1u << GAMES[list[i]].id;
            }
        }
        dispatch((arcade_input_t){.enc_knob = {0, 1, 0, 0}}, 0u);
    }
    assert(menu_cat == CAT_ALL && seen == 0xffffu);

    dispatch((arcade_input_t){.turn = -1}, 0u);
    assert(menu_sel[CAT_ALL] == 15u && menu_top[CAT_ALL] == 11u);
    dispatch((arcade_input_t){.turn = 17}, 0u);
    assert(menu_sel[CAT_ALL] == 0u && menu_top[CAT_ALL] == 0u);
    press(BTN_SEL, 0u);
    assert(menu_sel[CAT_ALL] == 1u);
    press(BTN_OCT_DOWN, 0u);
    assert(menu_cat == CAT_FM1);
    dispatch((arcade_input_t){.turn = 2}, 0u);
    press(BTN_OCT_UP, 0u);
    assert(menu_cat == CAT_ALL && menu_sel[CAT_ALL] == 1u);
    press(BTN_OCT_DOWN, 0u);
    assert(menu_sel[CAT_FM1] == 2u);
    press(BTN_ARP, 0u);
    assert(active_game >= 0 && GAMES[active_game].cat == CAT_FM1);
    press(BTN_HOME, 0u);
    assert(active_game < 0);
    select_all();
    launch_game((uint8_t)NUM_GAMES); /* invalid registry index rejected */
    assert(active_game < 0);
    dispatch((arcade_input_t){.held_keys = MASK_KEY_F}, 0u);
    assert(active_game < 0); /* held key alone is not a launch edge */

    for (i = 0u; i < NUM_GAMES; i++) {
        uint8_t id = GAMES[i].id;
        start_game(id);
        assert(host_leds & ((uint64_t)1u << BTN_HOME));
        assert(host_leds & ((uint64_t)1u << BTN_PLAY));
        press(BTN_HOME, 0u);
        assert(active_game < 0 && bgm_enabled == 0u);
        printf("launch/play/HOME: %s\n", GAMES[i].name);
    }
}

static void test_snake(void)
{
    start_game(GID_SNAKE);
    snk.fx = snk.x[0] + 1u; snk.fy = snk.y[0];
    key(MASK_KEY_C, 0u); /* reverse direction is illegal */
    assert(snk.qn == 0u);
    idle(165u);
    assert(snk.dir == SNK_RIGHT && snk.len == 4u && snk.score == 1u);
    assert(save_data.hi[GID_SNAKE] == 1u);
    uint8_t x = snk.x[0];
    press(BTN_PLAY, 0u);
    idle(1000u);
    assert(snk.st == SNK_PAUSE && snk.x[0] == x);
    press(BTN_PLAY, 0u);
    snk.x[0] = SNK_W - 1u;
    idle(165u);
    assert(snk.st == SNK_OVER);
    press(BTN_PLAY, 0u);
    assert(snk.st == SNK_PLAY && snk.score == 0u && snk.len == 3u);
    /* The only remaining cell is immediately ahead of the head. */
    snk.len = SNK_MAX - 1u; snk.score = SNK_MAX - 4u;
    snk.x[0] = 0u; snk.y[0] = 0u; snk.dir = SNK_RIGHT; snk.qn = 0u;
    for (uint32_t i = 1u; i < snk.len; i++) {
        uint32_t cell = i + 1u;
        snk.x[i] = (uint8_t)(cell % SNK_W);
        snk.y[i] = (uint8_t)(cell / SNK_W);
    }
    for (uint32_t i = 0u; i < 10u; i++) {
        assert(snk_spawn_food() && snk.fx == 1u && snk.fy == 0u);
    }
    snk_step();
    assert(snk.st == SNK_WON && snk.len == SNK_MAX && snk.score == SNK_MAX - 3u);
    assert(!snk_spawn_food() && save_data.hi[GID_SNAKE] == snk.score && scores_flush_req);
    press(BTN_PLAY, 0u);
    assert(snk.st == SNK_PLAY && snk.len == 3u && snk.score == 0u);
    press(BTN_HOME, 0u);
    assert(active_game < 0);
}

static void test_tetris(void)
{
    uint32_t x;
    start_game(GID_TETRIS);
    memset(tet.board, 0, sizeof tet.board);
    for (x = 0u; x < TET_W; x++)
        if (x < 3u || x > 6u) tet.board[TET_H - 1u][x] = 2u;
    tet.piece = 0u; tet.rot = 0u; tet.px = 3; tet.py = TET_H - 2;
    assert(tet_fits(0u, 0u, tet.px, tet.py));
    assert(!tet_fits(0u, 0u, -1, tet.py));
    key(MASK_KEY_D, 0u);
    assert(tet.lines == 1u && tet.score == 10u && save_data.hi[GID_TETRIS] == 10u);
    for (x = 0u; x < TET_W; x++) assert(tet.board[TET_H - 1u][x] == 0u);
}

static void test_arkanoid(void)
{
    start_game(GID_ARKANOID);
    dispatch((arcade_input_t){.turn = 100}, 16u);
    assert(ark.pad_x == ARK_BX + ARK_BW - ARK_PAD_W - 1 && ark.stuck);
    assert(ark.bx == (ark.pad_x + ARK_PAD_W / 2 - ARK_BALL_SZ / 2) * 256);
    press(BTN_PLAY, 0u);
    assert(!ark.stuck);
    ark.bx = (ARK_BRK_X0 + 2) * 256; ark.by = (ARK_BRK_Y0 + 2) * 256;
    ark.vx = 0; ark.vy = -256;
    idle(16u);
    assert(!ark.bricks[0][0] && ark.bricks_left == ARK_ROWS * ARK_COLS - 1u);
    assert(ark.vy > 0 && ark.score == 25u && save_data.hi[GID_ARKANOID] == 25u);
}

static void test_outrun(void)
{
    start_game(GID_OUTRUN);
    orun.speed = 278;
    orun.pos = orun.next_cp - 1u;
    orun.score = 599u;
    orun.cars[0].z = 400u;
    dispatch((arcade_input_t){.held_keys = MASK_KEY_F}, 30u);
    assert(orun.speed == 280 && orun.next_cp == 1100u * 128u && orun.time_s == 60u);
    assert(orun.score >= 600u && save_data.hi[GID_OUTRUN] == orun.score);
    dispatch((arcade_input_t){.held_keys = MASK_KEY_D}, 30u);
    assert(orun.speed == 270);
    uint32_t generation = bgm_gen;
    press(BTN_PLAY, 0u);
    assert(orun.st == OR_PAUSE && bgm_paused);
    press(BTN_PLAY, 0u);
    assert(orun.st == OR_PLAY && !bgm_paused && bgm_gen == generation);
    press(BTN_PLAY, 0u); press(BTN_FX, 0u);
    assert(orun.bgm_mode == 3u && bgm_enabled == 2u && bgm_paused);
    press(BTN_PLAY, 0u);
    assert(orun.st == OR_PLAY && bgm_enabled == 3u && !bgm_paused);
    press(BTN_PLAY, 0u); press(BTN_FX, 0u); press(BTN_FX, 0u);
    assert(orun.bgm_mode == 0u && bgm_enabled == 3u);
    press(BTN_PLAY, 0u);
    assert(orun.st == OR_PLAY && bgm_enabled == 0u && !bgm_paused);
}

static void test_hero(void)
{
    open_game(GID_HERO);
    press(BTN_OCT_UP, 0u);
    assert(hr.high_mode == 1u);
    dispatch((arcade_input_t){.turn = 1}, 0u);
    assert(hr.song_idx == 1u);
    press(BTN_PLAY, 0u);
    assert(hr.st == HR_PLAY && hr.track == &BGM_TRACKS[1] && bgm_track == hr.track);
    press(BTN_PLAY, 0u);
    assert(hr.st == HR_PAUSE && bgm_paused);
    press(BTN_PLAY, 0u);
    assert(hr.st == HR_PLAY && !bgm_paused);
    /* Detailed note, hit and loop timing is exercised by hero_timing_test.c. */
}

static void test_frogger(void)
{
    start_game(GID_FROGGER);
    frg.fx = 0; frg.fy = 0;
    idle(35u);
    assert(frg.goals[0] && frg.score == 50u && frg.fy == 12);
    assert(save_data.hi[GID_FROGGER] == 50u);
    frg.fx = 0; frg.fy = 0;
    idle(35u);
    assert(frg.lives == 2u && frg.fy == 12);
}

static void test_galaga(void)
{
    start_game(GID_GALAGA);
    uint8_t alive = gal.alive_cnt;
    gal.shot[0].active = 1u;
    gal.shot[0].x = gal.form_x + gal.form_dir * 2 + 5;
    gal.shot[0].y = 34 + 9;
    idle(30u);
    assert(!gal.alien[0][0].alive && !gal.shot[0].active);
    assert(gal.alive_cnt == alive - 1u && gal.score == 40u && save_data.hi[GID_GALAGA] == 40u);
}

static void test_pacman(void)
{
    start_game(GID_PACMAN);
    assert(!pac_can_go(-1, 0) && pac_can_go(-1, 9));
    pac.px = 0; pac.py = 9; pac.dir = pac.next_dir = 2u;
    pac.maze[9][PAC_W - 1u] = 3u;
    uint16_t dots = pac.dots_left;
    key(MASK_KEY_C, 145u);
    assert(pac.px == PAC_W - 1u && pac.py == 9);
    assert(pac.maze[9][PAC_W - 1u] == 0u && pac.dots_left == dots - 1u);
    assert(pac.fright_t == 40u && pac.score == 10u && save_data.hi[GID_PACMAN] == 10u);
    pac.px = 0; pac.py = 9; pac.dir = pac.next_dir = 2u;
    pac.maze[9][PAC_W - 1u] = 2u;
    pac.dots_left = 1u;
    key(MASK_KEY_C, 145u);
    assert(pac.score == 111u && save_data.hi[GID_PACMAN] == 111u);
    pac.px = 0; pac.py = 9; pac.dir = pac.next_dir = 2u;
    pac.maze[9][PAC_W - 1u] = 0u;
    pac.fright_t = 40u;
    pac.g[0].x = PAC_W - 1u; pac.g[0].y = 9;
    key(MASK_KEY_C, 145u);
    assert(pac.score == 136u && save_data.hi[GID_PACMAN] == 136u);
    press(BTN_HOME, 0u);
    assert(active_game < 0 && scores_flush_req && save_data.hi[GID_PACMAN] == 136u);
    /* Drive the same deferred-save path used by the main loop, with SFX only. */
    for (uint32_t i = 0u; i < 250u; i++) {
        int32_t audio[HALF_FRAMES * 2u] = {0};
        app_audio(audio, HALF_FRAMES);
        fm1_ms += 6u;
        arcade_poll_scores();
    }
    arcade_save_t saved;
    assert(settings_load(&saved, sizeof saved) == 0 && saved.hi[GID_PACMAN] == 136u);
}

static void test_dino(void)
{
    start_game(GID_DINO);
    key(MASK_KEY_F, 24u);
    assert(dino.y < 0 && dino.vy < 0);
    dino.y = dino.vy = 0;
    dino.obs[0].active = 1u; dino.obs[0].type = 0u;
    dino.obs[0].x = DINO_X + dino.speed; dino.obs[0].y = DINO_GROUND_Y;
    idle(24u);
    assert(dino.st == DINO_OVER);
    press(BTN_PLAY, 0u);
    assert(dino.st == DINO_PLAY && dino.score == 0u);
}

static void test_flappy(void)
{
    start_game(GID_FLAPPY);
    flp.by = 110 * 256; flp.vy = 0;
    flp.pipe[0].x = FLP_BIRD_X - FLP_PIPE_W;
    idle(24u);
    assert(flp.pipe[0].passed && flp.score == 1u && save_data.hi[GID_FLAPPY] == 1u);
    idle(24u);
    assert(flp.score == 1u); /* a pipe is counted once */
    flp.by = 205 * 256; flp.vy = 256;
    idle(24u);
    assert(flp.st == FLP_OVER);
    press(BTN_PLAY, 0u);
    assert(flp.st == FLP_PLAY && flp.score == 0u);
}

static void test_circus(void)
{
    start_game(GID_CIRCUS);
    dispatch((arcade_input_t){.down_keys = MASK_KEY_F, .held_keys = MASK_KEY_E}, 30u);
    assert(crc.y < 0 && crc.jump_vx == 3);
    int32_t x = crc.world_x;
    dispatch((arcade_input_t){.held_keys = MASK_KEY_C}, 30u);
    assert(crc.world_x == x + 3); /* momentum stays locked in the air */
    crc.world_x = CRC_GOAL_X - 1; crc.y = crc.vy = 0;
    dispatch((arcade_input_t){.held_keys = MASK_KEY_E}, 30u);
    assert(crc.stage == 2u && crc.score == 500u && save_data.hi[GID_CIRCUS] == 500u);
}

static void test_ladybug(void)
{
    start_game(GID_LADYBUG);
    lb.px = 1; lb.py = 1; lb.dir = lb.next_dir = 0u;
    lb.map[1][2] = 5u;
    assert(!lb_can_pass(2, 1, 1u, 0u) && lb_can_pass(2, 1, 1u, 1u));
    key(MASK_KEY_E, 135u);
    assert(lb.px == 2 && lb.py == 1 && lb.map[1][2] == 6u);
    assert(!lb_can_pass(2, 1, 0u, 0u) && lb_can_pass(2, 1, 1u, 0u));
}

static void test_digdug(void)
{
    uint32_t i;
    start_game(GID_DIGDUG);
    dd.px = 3; dd.py = 3; dd.dir = 0u;
    for (i = 0u; i < DD_NENEM; i++) dd.en[i].alive = 0u;
    dd.en[0].alive = 1u; dd.en[0].inflate = 0u; dd.en[0].x = 4; dd.en[0].y = 3;
    key(MASK_KEY_F, 0u);
    assert(dd.en[0].alive && dd.en[0].inflate == 1u);
    key(MASK_KEY_F, 0u);
    assert(dd.en[0].alive && dd.en[0].inflate == 2u);
    key(MASK_KEY_F, 0u);
    assert(!dd.en[0].alive && dd.score == 200u && save_data.hi[GID_DIGDUG] == 200u);
    dd.px = 0; dd.dir = 2u;
    key(MASK_KEY_F, 0u); /* left edge must not index outside the mine */
    assert(dd.score == 200u);
}

static void test_gorillas(void)
{
    start_game(GID_GORILLAS);
    int32_t y = gor.bld_top[0] + 8;
    assert(gor_is_solid(12, y));
    gor_carve_crater(12, y, 4);
    assert(!gor_is_solid(12, y) && gor_is_solid(18, y));
    assert(!gor_is_solid(-1, y));
    dispatch((arcade_input_t){.turn = 100, .enc_knob = {0, 100, 0, 0}}, 0u);
    assert(gor.ang[0] == 5 && gor.pwr[0] == 99);
    press(BTN_PLAY, 0u);
    assert(gor.st == GOR_FLY && gor.vx > 0 && gor.vy < 0 && gor.shots_this_round == 1u);
}

static void sim_wait_for_input(void)
{
    uint32_t i;
    for (i = 0u; i < 2u * SIM_MAX_SEQ + 2u && sim.st != SIM_INPUT; i++) idle(1000u);
    assert(sim.st == SIM_INPUT);
}

static void test_simon(void)
{
    start_game(GID_SIMON);
    assert(sim.seq_len == 1u && sim.lit_pad == (int8_t)sim.seq[0]);
    sim_wait_for_input();
    key(1u << 1, 0u); /* not one of the active pads */
    assert(sim.st == SIM_INPUT && sim.inp_idx == 0u);
    key(1u << sim_key_id(sim.seq[0]), 0u);
    assert(sim.st == SIM_NICE && sim.score == 10u && save_data.hi[GID_SIMON] == 10u);
    sim_wait_for_input();
    assert(sim.seq_len == 2u);
    key(1u << sim_key_id((uint8_t)((sim.seq[0] + 1u) % sim_nkeys())), 0u);
    assert(sim.st == SIM_OVER);
    press(BTN_PLAY, 0u);
    assert(sim.st == SIM_SHOW_ON && sim.score == 0u);
}

static void test_2048(void)
{
    start_game(GID_2048);
    uint8_t row[] = {1u, 1u, 1u, 1u};
    uint8_t max_exp = 0u;
    int won = 0;
    assert(g2048_slide_line(row, &max_exp, &won));
    assert(row[0] == 2u && row[1] == 2u && row[2] == 0u && row[3] == 0u);
    assert(g2048.score == 8u && max_exp == 2u && !won);
    g2048.score = 0u;
    memset(g2048.grid, 0, sizeof g2048.grid);
    g2048.grid[0][0] = g2048.grid[0][1] = 10u;
    key(MASK_KEY_C, 0u);
    assert(g2048.grid[0][0] == 11u && g2048.st == G2048_WON);
    assert(g2048.score == 2048u && save_data.hi[GID_2048] == 2048u);
    press(BTN_PLAY, 0u);
    assert(g2048.st == G2048_PLAY);
    memset(g2048.grid, 0, sizeof g2048.grid);
    g2048.grid[0][0] = 1u;
    key(MASK_KEY_C, 0u); /* blocked direction while other moves remain */
    assert(g2048.st == G2048_PLAY && g2048.grid[0][0] == 1u);
    for (uint32_t r = 0u; r < 4u; r++)
        for (uint32_t c = 0u; c < 4u; c++)
            if (r || c) assert(g2048.grid[r][c] == 0u);

    /* At the representation's maximum tile, equal neighbors cannot merge. */
    memset(g2048.grid, 15, sizeof g2048.grid);
    assert(!g2048_has_moves());
    key(MASK_KEY_C, 0u);
    assert(g2048.st == G2048_OVER);
    press(BTN_PLAY, 0u);
    assert(g2048.st == G2048_PLAY && g2048.score == 0u);
}

int main(void)
{
    arcade_rng = 0x12345678u;
    test_menu_and_launches();
    test_snake(); test_tetris(); test_arkanoid(); test_outrun();
    test_hero(); test_frogger(); test_galaga(); test_pacman();
    test_dino(); test_flappy(); test_circus(); test_ladybug();
    test_digdug(); test_gorillas(); test_simon(); test_2048();
    puts("All 16 arcade game regressions passed");
    return 0;
}
