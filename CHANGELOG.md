# Changelog

English | [Italiano](CHANGELOG.it.md)

All notable changes to **Cozy FM-1 Games** are documented in this file.

## [0.13.0] - 2026-12-30

### Added
- **Synth Hero latency calibration & song results** ([#19](https://github.com/gaskb/cozy-fm1-games/issues/19)): configurable ±150 ms latency compensation (manual ±5 ms step or tap-to-beat, persisted in dedicated journaled blobs `2`/`3` with range validation and reset) plus an end-of-song results screen showing score, accuracy, hits/misses, max combo, new high score, and one-press replay.
- **OutRun progressive scenery** ([#20](https://github.com/gaskb/cozy-fm1-games/issues/20)): original fixed-point interpolated atmosphere evolving smoothly across checkpoints (Coastal Afternoon → Golden Sunset → Synthwave Dusk → Desert Dawn), with descending sun, shifting sky/mountain/palm palettes, procedural roadside grass accents, and pause/reset preservation.
- Dual-board host regression tests for Synth Hero calibration/results (`tests/hero_timing_test.c`) and OutRun progressive scenery (`tests/outrun_scenery_test.c`), wired into PR CI and ASan/UBSan.

### Changed
- **Unified game UI & model-aware hints** ([#18](https://github.com/gaskb/cozy-fm1-games/issues/18)): standardized Pause and Game Over banners (`arcade_draw_pause_banner`, `arcade_draw_gameover_banner`) and FM-1 vs SMK-37 control labels (`HOME`/`PATCH`, `EDIT`/`PARA`, `KNOB1`/`K5`, `KNOB2`/`K6`, and SMK-37 screen cues in Synth Simon) across all 16 games.
- Package identities: `FM-1_02701300`, `SMK-37 Pro_0270130`, `SMK-37 Elite_0270130`, `MKE-P37_0270130`.

## [0.12.0] - 2026-12-30

### Added
- **Power-fail-safe flash persistence** ([#14](https://github.com/gaskb/cozy-fm1-games/issues/14)): two-copy journal (`firmware/src/arcade_flash_journal.h`) staging validated backups in `blob 6` (high scores) and `blob 1` (preferences) before committing `v0.11.x`-compatible records to `SETTINGS_AT` and `blob 0`, with NOR fault-injection tests across both boards and rollback documentation (`docs/FLASH-RECOVERY.md`).
- **PR CI & exact release package validation** ([#15](https://github.com/gaskb/cozy-fm1-games/issues/15)): automatic PR/push CI workflow (`.github/workflows/ci.yml`) running HAL/MMIO checks, dual-board host regressions, and ASan + UBSan; deterministic release identities (`tools/release_id.py`) covering `v1.0.0` and non-colliding `-rcN` prereleases; pre-upload verification of all four exact `.fwsc` packages and `SHA256SUMS` (`tools/validate_release.py`).
- **Reproducible build dependencies** ([#16](https://github.com/gaskb/cozy-fm1-games/issues/16)): pinned JieLi AC79 SDK commit/digests, JieLi Linux toolchain binary digests, and Python/Pillow versions in `tools/build_deps.json` and `requirements-ci.txt`, enforced by `tools/verify_deps.py`, `tools/build.py`, and `tools/get_toolchain.sh` (`docs/BUILD-DEPS.md`).

### Changed
- **Asset & licensing audit** ([#17](https://github.com/gaskb/cozy-fm1-games/issues/17)): documented provenance and licences for all distributed resources in `LICENSING.md` and removed upstream non-GPL Dinghy logo files (`assets/logo.svg`, `assets/logo.png`).
- Package identities: `FM-1_02701200`, `SMK-37 Pro_0270120`, `SMK-37 Elite_0270120`, `MKE-P37_0270120`.

## [0.11.1] - 2026-12-29

### Fixed
- **OutRun** ([#10](https://github.com/gaskb/cozy-fm1-games/issues/10)): apply a changed radio station on pause/resume, including OFF; preserve the sequencer when the choice is unchanged.
- **Pac-Man** ([#11](https://github.com/gaskb/cozy-fm1-games/issues/11)): immediately record level-end and frightened ghost bonuses, including immediate HOME.
- **Snake** ([#12](https://github.com/gaskb/cozy-fm1-games/issues/12)): bounded free-cell food placement and full-board victory with retry, HOME and persistent record.
- **Score limits** ([#13](https://github.com/gaskb/cozy-fm1-games/issues/13)): saturating arithmetic (65535) and consistent five-digit HUD/records across all 16 games; keep the v2 record layout. OutRun checkpoints and Dino milestones are independent from the capped displayed score.

### Added
- Dual-board host regression tests for these cases, all 16 score award paths at the limit, HUD widths and score compatibility.

### Changed
- Bilingual release information and test commands. Package identity: `FM-1_02701101`.

## [0.11.0] - 2026-12-29

### Added
- **Persistent global settings** ([#6](https://github.com/gaskb/cozy-fm1-games/issues/6)): `EDIT` from the menu opens music/SFX mutes and independent 0–100% levels, preferred rotary input, FM-1 LED NORMAL/DIM, and confirmed defaults or record resets. The SMK-37 family omits LED intensity.
- Versioned and validated preference storage in a separate CRC-protected blob; preserve the v2 score sector and remember the last selected category. Writes are coalesced, quiet, and retried with a bounded budget; menu status reports pending/error.
- Automated dual-board host tests for preference defaults, corruption, controls, independent audio, storage/retry and confirmation paths.

### Changed
- Bilingual user guide and settings screenshot. Package identity: `FM-1_02701100`.

## [0.10.2] - 2026-12-29

### Fixed
- **Synth Hero** ([#2](https://github.com/gaskb/cozy-fm1-games/issues/2)): synchronize note movement and judgment to the rendered audio frame counter, add a 1.4-second visual lead-in, preserve the sequencer and note positions across pause/resume, and keep timing continuous through delayed frames and loops. Saturate the score at 65535 and display five digits.
- **2048** ([#5](https://github.com/gaskb/cozy-fm1-games/issues/5)): distinguish unmergeable maximum-value tiles and detect Game Over when no valid move remains.

### Added
- Deterministic host tests for Synth Hero timing using synthetic events, both difficulty modes, repeated pauses and looping.
- Menu navigation and focused game-mechanic regressions for all 16 games, executed on FM-1 and SMK-37 host configurations in CI.

### Changed
- Bilingual release information and test commands. Package identity: `FM-1_02701002`.

## [0.10.1] - 2026-12-29

### Fixed
- **High scores** ([#1](https://github.com/gaskb/cozy-fm1-games/issues/1)): import valid v0.9.5 records into the existing 32-slot format; preserve v0.10.0 records. Defer HOME and Game Over flash writes until audio has drained, keep unsaved scores in RAM after a write failure and retry with a bounded budget. Legacy records already overwritten cannot be recovered.
- **Native host tests on macOS** ([#3](https://github.com/gaskb/cozy-fm1-games/issues/3)): keep large buffers in the `.pool` section on embedded builds and use normal host storage for the simulator. No local source changes are necessary on macOS.

### Added
- Automated high-score migration, invalid record, quiet-audio, failure and retry tests for FM-1 and SMK-37 host builds.

### Changed
- Bilingual README and changelog, installation/recovery guide, and documented GasKB Production workflow ([#4](https://github.com/gaskb/cozy-fm1-games/issues/4)).
- Package identity: `FM-1_02701001`.

## [0.10.0] - 2026-12-27

### Added
- **Audio Engine v3 (`arcade_audio.h`, `arcade_drums_pcm.h`, `outrun_bgm.h`, `tools/gen_drums.py`, `tools/mid2bgm.py`)**:
  - **8-piece 80s Arcade PCM Drum Kit** (22.05 kHz 8-bit signed PCM, interpolated 6-channel stereo mixer): punchy LinnDrum/SegaPCM kick, gated-reverb snare, handclap/rimshot, metallic closed & open hi-hat with choke, crash cymbal, pitch-shifted low/high tom & conga, and bandpass-filtered TR-808 cowbell.
  - **7 dynamic YM2151-inspired FM patches** driven by MIDI Program Changes (`BRASS`, `LEAD`, `BASS`, `PIANO`, `EP`, `BELL`, `PAD`) with 4-stage ADSR envelopes, 3-op dual-modulator harmonics, and Pitch Bend support.
  - **Full-length OutRun OST** (removed 88s cutoff): *Magical Sound Shower* (5:38), *Passing Breeze* (6:08), and *Splash Wave* (5:51, trimmed intro silence), with radio playback & `FX` station switching directly on the OutRun title screen and pause-safe resume (`bgm_set_paused`).
- **5-Tab Categorized Menu (`ALL`, `ARCADE`, `MAZE`, `PUZZLE`, `FM-1`)**: 5 visible rows per screen, dynamic proportional scrollbar, category switching via `OCT−`/`OCT+`, `KNOB2`, or `C`/`E`, multi-detent encoder scroll, and `ARP` random-game launch.
- **Gorillas** (`FM-1` tab): classic skyline artillery duel with **dual-knob controls** (`KNOB1` visual clockwise/CCW aim angle, `KNOB2` power), pixel-destructible building craters, wind indicator, smiling/shocked sun, and `1P VS CPU` + `2P DUEL` modes.
- **Synth Simon** (`FM-1` tab): FM audio-visual memory game driven by the FM-1's physical key LEDs (with `fm1_led_key_glow` dim landmarks and bright flash on active notes) in **Classic (4 keys: `C4, E4, G4, C5`)** and **Maestro (7 keys: `C4..B4`)** modes.
- **2048** (`PUZZLE` tab): cozy tile-sliding puzzle with alpha-blended colored tiles, pentatonic merge audio, 5-digit high score support, and endless mode past 2048.

### Changed
- **Unified Game Registry (`game_desc_t`) & Multi-Encoder Input (`arcade_input_t`)**: single Flash descriptor table for all 16 games, exposing all encoders (`SELECT`, `ALGORITHM`, `PRESETS`, `KNOB1..4`) uniformly to every game.
- **Fixed-Size Save Table & Deferred Flash Persistence**: `save_data` upgraded to a stable 32-slot `hi[]` array (`version = 2`) so future game additions never wipe user high scores; flash writes now happen only on Game Over (once audio is silent) or when returning to `HOME`, eliminating mid-game audio glitches and flash wear.
- **CI Workflow**: updated GitHub Actions in `.github/workflows/release.yml` to Node.js 24 native versions (`checkout@v7`, `setup-python@v7`, `upload-artifact@v7`, `attest-build-provenance@v4`, `action-gh-release@v3`).
- Fixed OutRun HUD buffer size (`hud1[17]`), menu version buffer, and SMK-37 `KEY_LED()` portability (`FM-1_02701000`).

## [0.9.5] - 2026-12-26

### Changed
- **Audio Engine v2 (`arcade_audio.h`, `tools/mid2bgm.py`, `outrun_bgm.h`)**:
  - Upgraded OutRun OST (*Magical Sound Shower*, *Passing Breeze*, *Splash Wave*) to **7-voice YM2151-inspired polyphonic FM** (feedback brass lead with delayed vibrato, counter-lead, punchy slap bass with sub-bass lift for small speakers, 3-voice polyphonic FM Electric Piano chords, bell/vibraphone) + **5-kit drum synth** (kick, pitched-body snare, closed/open hat, tom/conga).
  - Fixed MIDI chord/octave clobbering so melodies and full 3-note chords play cleanly (also improves **Synth Hero**).
  - Added **stereo panning + lightweight stereo arcade delay** (8 KB RAM) and soft-clipping.
  - Upgraded **Tetris & Circus Charlie BGM** (modulated pulse lead, FM bass, soft kick/hat pulse) and **arcade SFX** (pitch sweeps & filtered noise bursts) (`FM-1_02700905`).

## [0.9.4] - 2026-12-12

### Fixed
- **Bootloader / Update screen font**: added missing `J`, `Q`, `Z`, and `-` glyphs to `firmware/loader/ldr_screen.c` so the FM-1 flash screen renders `COZY-FM1` cleanly instead of `CO Y FM1` (`FM-1_02700904`).

## [0.9.3] - 2026-12-12

### Changed
- **Home Menu LEDs**: illuminated both `PLAY` and `REC` buttons on the Arcade home menu (and bound `REC` to launch the selected game alongside `PLAY`).
- **Tetris**: replaced instant hard-drop (`F` / `REC`) with controlled **2× fast drop** while holding `D` / `SEL` or `F` / `REC` (`FM-1_02700903`).

## [0.9.2] - 2026-12-11

### Changed
- **Circus Charlie** (complete rewrite): unified world coordinates, fixed well-spaced fire pots, huge 84px/72px unclipped flaming hoops with bonus money bags, locked-momentum jump arcs, 20m checkpoints, and respawn invulnerability.
- **Lady Bug** (complete rewrite): redesigned 15×15 maze with 100% reachable flowers and bypassable skulls (which also zap enemies for +100), real 4-way rotating turnstiles, staggered slower enemy bugs, freeze hearts (3s enemy freeze), and responsive held-key corner steering.
- **Dig Dug** (complete rewrite): visible 2-tile connected harpoon hose, hold-or-tap auto-pump (`F` / `REC`) that stuns & pops enemies, slower fair enemy patrol with single-ghost blinking eyes, 0.9s rock wobble warning, and safe enemy-reset respawn (`FM-1_02700902`).

## [0.9.1] - 2026-12-11

### Fixed
- **Circus Charlie**: enlarged flaming hoops (`76px` / `62px`), tuned jump height, and made pass-through hitboxes much more forgiving (`FM-1_02700901`).

## [0.9] - 2026-12-11

### Added
- **Circus Charlie**: lion jump through flaming hoops & fire pots along the 100m arena with upbeat circus march chiptune BGM (`FX` toggles music).
- **Lady Bug**: 15×15 maze with rotating turnstile doors that flip 90° to block pursuing bugs, flowers, hearts, and skulls.
- **Dig Dug**: underground tunnel digging, falling rocks, and air-pump enemy inflation (`F` / `REC`).
- Expanded Arcade menu to **13-in-1** (`FM-1_02700900`) with per-game LED lighting and 4-digit persistent high scores.

## [0.8.2] - 2026-11-27

### Fixed
- **4-digit High Score HUD**: extended `HI` display from 3 digits (`999`) to 4 digits (`9999`) in **Arkanoid**, **Frogger**, **Galaga**, and **Pac-Man** (`FM-1_02700802`).

## [0.8.1] - 2026-11-27

### Changed
- **8-digit package identity (`FM-1_02700801`)**: `FM-1_027xyyzz` format for FM-1 (`SMK-37 *_027xyyz` for SMK-37) for full compatibility with The Firmware Hub.

## [0.8] - 2026-11-26

### Added
- **Per-game LED mapping** (`arcade_update_leds`): active buttons and piano keys light up automatically to match the current screen (`PLAY` lit during gameplay, `HOME` lit to return to menu).
- **Real-hardware showcase** in `photos/` and `README.md` (`menu.gif`, `outrun-title.gif`, `outrun-play.gif`, `fm1-arcade-demo.gif`).
- **The Firmware Hub manifest** (`fmhub.json`) and unique package identity **`FM-1_02700800`** (`FM-1_027xyyzz`).

## [0.7] - 2026-11-19

### Added
- **Chrome Dino Run**: offline T-Rex runner with jumping, ducking, cacti, pterodactyls, and day/night cycles.
- **Flappy Bird**: pipe-dodging flyer with pentatonic synth notes on every flap.

## [0.6] - 2026-11-17

### Added
- **Synth Hero**: Guitar Hero-style rhythm game synced to the OutRun MIDI tracks, with **BASE** (7 white keys) and **HIGH** (12 chromatic keys) modes.
- **Frogger**: 13-row road & river crossing with 5 home lilypads.
- **Galaga**: scrolling starfield, swaying alien formation, dive-bombers, and twin-laser starfighter.
- **Pac-Man**: 19×19 maze, dots, blinking power pellets, and 4 colored ghosts.
- Scrollable 8-in-1 Arcade menu.

## [0.5] - 2026-11-17

### Added
- **OutRun OST from real MIDI**: 4-voice 2-op FM synthesis + synthesized drums (`Kick`, `Snare`, `Hi-Hat`) playing *Magical Sound Shower*, *Passing Breeze*, and *Splash Wave*.

### Changed
- Reduced OutRun traffic to 1 opponent car at a time for smoother gameplay.

## [0.4] - 2026-11-17

### Added
- **OutRun**: pseudo-3D raster road racer with sunset parallax, palm trees, checkpoints, and Testarossa sprite.

## [0.3] - 2026-11-17

### Added
- **3-in-1 Arcade menu** with persistent flash high scores.
- **Tetris**: classic 10×20 board, wall kicks, NEXT preview, hard drop, and 2-voice *Korobeiniki* chiptune BGM.
- **Arkanoid**: 5×9 colored bricks, Q8 fixed-point physics, and rotary paddle control via `KNOB1` / `SELECT`.

## [0.1 - 0.2] - 2026-11-17

### Added
- Initial **Snake** firmware on Dinghy (`STORE_MAGIC = "SNK1"`) with chiptune SFX and piano D-pad mapping (`C` = Left, `D` = Down, `E` = Right, `C#`/`D#` = Up).
