# Cozy FM-1 Games (`cozy-fm1-games`)

English | [Italiano](README.it.md)

[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support-orange?style=flat&logo=kofi)](https://ko-fi.com/gaskb)

16-in-1 Arcade & Synth firmware for the **M-VAVE FM-1** pocket synthesizer, built on [Dinghy](https://github.com/zvenson/dinghy) (Felucca / SLOOP platform).

![FM-1 Arcade on Real Hardware](photos/fm1-arcade-demo.gif)

## On Real Hardware

| Arcade Menu | OutRun Title | OutRun Gameplay |
| :---: | :---: | :---: |
| ![Menu](photos/menu.gif) | ![OutRun Title](photos/outrun-title.gif) | ![OutRun Play](photos/outrun-play.gif) |

## What's New in `v0.13.0`

- **Synth Hero latency calibration & song results**: configurable ±150 ms audio/visual latency compensation (`EDIT` or `FX` from Synth Hero's title screen: manual ±5 ms steps or tap-to-beat, persisted in journaled blobs `2`/`3` with `REC` reset) plus an end-of-song results screen with score, accuracy, hits/misses, max combo, new high score, and one-press replay.
- **OutRun progressive scenery**: smooth fixed-point interpolated atmosphere evolving across checkpoints (Coastal Afternoon → Golden Sunset → Synthwave Dusk → Desert Dawn), with descending sun, shifting sky/mountain/palm palettes, procedural roadside grass accents, and pause/reset preservation.
- **Unified game UI & model-aware hints**: standardized Pause and Game Over banners and FM-1 vs SMK-37 control labels (`HOME`/`PATCH`, `EDIT`/`PARA`, `KNOB1`/`K5`, `KNOB2`/`K6`, and SMK-37 screen cues in Synth Simon) across all 16 games.
- Dual-board host regression tests for Synth Hero calibration/results (`tests/hero_timing_test.c`) and OutRun scenery (`tests/outrun_scenery_test.c`), wired into PR CI and ASan/UBSan.
- Package identities: `FM-1_02701300`, `SMK-37 Pro_0270130`, `SMK-37 Elite_0270130`, `MKE-P37_0270130`.

## Highlights from `v0.12.0`

- **Power-fail-safe flash persistence**: two-copy journal (`firmware/src/arcade_flash_journal.h`) staging validated backups in `blob 6` (high scores) and `blob 1` (preferences) before committing `v0.11.x`-compatible records, verified with NOR fault-injection tests on both boards ([flash recovery guide](docs/FLASH-RECOVERY.md)).
- **PR CI & exact release package validation**: automatic PR/push CI (`.github/workflows/ci.yml`) with HAL/MMIO checks, dual-board host regressions, and ASan + UBSan; deterministic release identities (`tools/release_id.py`) and pre-upload validation of all four `.fwsc` packages + `SHA256SUMS` (`tools/validate_release.py`).
- **Reproducible build dependencies & licensing audit**: pinned JieLi SDK, toolchain, and Python digests (`tools/build_deps.json`, [build dependency notes](docs/BUILD-DEPS.md)) and full asset provenance in [LICENSING.md](LICENSING.md).
- Package identities: `FM-1_02701200`, `SMK-37 Pro_0270120`, `SMK-37 Elite_0270120`, `MKE-P37_0270120`.

## Highlights from `v0.11.1`

- **OutRun** applies a station selected during pause on resume, including OFF, and keeps the playback clock when the station is unchanged.
- **Pac-Man** includes level completion and frightened ghost bonuses in the record immediately.
- **Snake** selects food only among free cells and celebrates a completed board with a victory screen.
- **All 16 games** use saturating scores (maximum 65535) and five-digit score formatting; the existing v2 records remain compatible. OutRun checkpoints and Dino milestones continue beyond the displayed score cap.
- Automated score-limit and HUD regression tests for all 16 games on both board configurations. Package identity: `FM-1_02701101`.

## Highlights from `v0.11.0`

- **Persistent global SETTINGS** from the arcade menu (`EDIT`), with independent music/SFX levels and mutes, rotary input preference, and FM-1 LED intensity.
- The last menu category is remembered; settings and score resets require deliberate confirmation. Preferences use a separate versioned flash record, retaining the current high-score format.
- New automated preference, mixer, confirmation, validation and flash-retry tests on FM-1 and SMK-37 hosts.
- Package identity: `FM-1_02701100`.

## Global settings

![Settings screen, host simulator](docs/settings.png)

Press **`EDIT`** (`PARA` on SMK-37) from the arcade menu. Turn `KNOB1`/`SELECT` or use `ENV`/`SEL` to pick a row; turn `KNOB2` or press `OCT−`/`OCT+` to change it. Piano `C`/`E` also adjusts the value, and `C#`–`D#`/`D` moves up/down. `PLAY` toggles choices or opens a confirmation, and `HOME` saves and returns to the menu.

| Setting | Behavior |
| --- | --- |
| MUSIC / SFX | Independently enable or mute each channel; Synth Hero's timing remains active when music is muted. |
| MUSIC LEVEL / SFX LEVEL | 0–100% in 10% increments, with the physical master volume still controlling the final output. |
| ROTARY INPUT | `BOTH` (default), `KNOB1` or `SELECT` for the shared rotary input in games. Menu/setup and key/button controls remain available. |
| LED LEVEL | FM-1 only: `NORMAL` or `DIM` (one in four active-LED scan frames; glow landmarks remain visible). |
| RESET DEFAULTS | Restore volume, toggles, controls, LED level and menu category; retain records. |
| CLEAR RECORDS | Reset all high scores. Confirmation starts on `NO`; choose `YES` and press `PLAY` to confirm. `HOME` cancels. |

SMK-37 Pro, Elite and MKE-P37 use button/pad LEDs with no exposed global intensity control, so the LED row is omitted. On those models `SELECT` is K2, `KNOB1` is K5 and `KNOB2` is K6; [model notes](docs/SMK37.md) describe the panel mapping.

Changes apply immediately in RAM. On leaving settings, the firmware saves once audio has drained. The last category saves after five seconds of inactivity in the arcade menu. Wait until `SAVING` disappears before powering off; `SAVE ERROR` means the retry budget was exhausted. Open settings and leave with `HOME` to retry. Since `v0.12.0`, high scores (`SETTINGS_AT` + `blob 6`), preferences (`blob 0` + `blob 1`), and Synth Hero calibration (`blob 2` + `blob 3`) use a power-fail-safe two-copy flash journal so an interrupted write recovers automatically from the validated backup while staying compatible with `v0.11.x`; see [flash recovery notes](docs/FLASH-RECOVERY.md).

## Highlights from `v0.10.2`

- **Synth Hero** uses the audio engine's rendered-frame clock for note timing and scoring, including a 1.4-second visual lead-in. Pause freezes both playback and note timing; resume continues from the same position. Both difficulty modes retain 120 ms PERFECT and 250 ms GOOD timing windows, with note positions independent of screen refresh delays.
- **Arcade regression suite** covers menu category selection, launching, playing and returning HOME for all 16 games, plus focused mechanics and relevant boundary cases, on both FM-1 and SMK-37 host builds.
- **2048** correctly detects a blocked board at the maximum representable tile and enters Game Over instead of getting stuck.
- Package identity: `FM-1_02701002`.

## Highlights from `v0.10.1`

- Preserve the 13 high scores from v0.9.5 when upgrading, if the legacy record is still present. Existing v0.10.0 records retain their format.
- Save on Game Over or HOME after audio has drained. Failed flash writes keep scores in RAM, with up to three attempts per save request.
- Run the host simulator natively on macOS, with automated score migration and retry tests on both board configurations.
- Bilingual user and release documentation. Package identity: `FM-1_02701001`.

## Install and recover

Download the package for your exact keyboard model from the [latest release](https://github.com/gaskb/cozy-fm1-games/releases/latest). Firmware packages are also available through [The Firmware Hub](https://thefirmwarehub.com/).

| Model | v0.13.0 package |
| --- | --- |
| FM-1 | `cozy-fm1-games-0.13.0.fwsc` |
| SMK-37 Pro | `cozy-fm1-games-0.13.0-smk37.fwsc` |
| SMK-37 Elite | `cozy-fm1-games-0.13.0-smk37-elite.fwsc` |
| MKE-P37 | `cozy-fm1-games-0.13.0-smk37-mke.fwsc` |

Connect the keyboard by USB and follow the Firmware Hub installer. Alternatively, from this repository with Python 3 and the MIDI dependencies installed:

```sh
python3 -m pip install mido python-rtmidi
python3 tools/fm1_install.py --info
python3 tools/fm1_install.py PATH_TO_MODEL_PACKAGE.fwsc
```

The installer checks the device model. Keep USB connected until installation completes. If interrupted and the device remains in update mode, reconnect USB and run the same installation again. On the FM-1, hold **OCT−** at power-on to enter USB rescue. See [recovery details](docs/RULES.md#when-it-crashes), [flash recovery notes](docs/FLASH-RECOVERY.md), and [SMK-37 model notes](docs/SMK37.md). For a firmware rollback, use the matching package from [v0.12.0](https://github.com/gaskb/cozy-fm1-games/releases/tag/v0.12.0); `v0.13.0` keeps the `v0.11.x`/`v0.12.0` score and preference formats. Returning to another firmware family or an older score format may reset records. Legacy scores already overwritten by v0.10.0 cannot be recovered by migration.

## Highlights from `v0.10.0`

- **Audio Engine v3 (`arcade_audio.h`, `arcade_drums_pcm.h`, `outrun_bgm.h`)**:
  - **Full-length OutRun OST** (no 88s cutoff): *Magical Sound Shower* (5:38), *Passing Breeze* (6:08), and *Splash Wave* (5:51) — also improving **Synth Hero**, plus live radio playback & `FX` station switching right from the OutRun title screen and pause-safe resume.
  - **8-piece 80s Arcade PCM Drum Kit** (22.05 kHz 8-bit interpolated stereo mixer, ~44 KB in Flash): LinnDrum/SegaPCM kick, gated-reverb snare, handclap, metallic closed/open hi-hat with choke, crash cymbal, pitch-shifted low/high tom & conga, and bandpass-filtered TR-808 cowbell.
  - **7 dynamic YM2151-inspired FM patches** driven by MIDI Program Changes (`BRASS`, `LEAD`, `BASS`, `PIANO`, `EP`, `BELL`, `PAD`) with 4-stage ADSR envelopes, 3-op harmonic color, and Pitch Bend.
- **5-Tab Categorized Menu (`ALL`, `ARCADE`, `MAZE`, `PUZZLE`, `FM-1`)**: 5 visible rows, dynamic proportional scrollbar, `OCT−`/`OCT+` / `KNOB2` / `C`–`E` tab switching, multi-detent encoder scroll, and `ARP` random launch.
- **3 New Games (`16-in-1`)**: **Gorillas** (dual-knob artillery with destructible skyline craters, 1P vs CPU & 2P Duel), **Synth Simon** (FM chime memory game using physical key LEDs + dim glow landmarks), and **2048** (cozy tile-sliding puzzle with pentatonic merge audio).
- **Architecture & Flash Reliability**: unified `game_desc_t` registry, full multi-encoder `arcade_input_t`, fixed 32-slot high-score storage (`version = 2`), and deferred flash writes.
- **Package identity**: `FM-1_02701000` (`FM-1_027xyyzz`).

See [CHANGELOG.md](CHANGELOG.md) for the full version history.

## Games Included

1. **Gorillas** *(FM-1)* — Dual-knob artillery duel (`KNOB1` angle, `KNOB2` power), destructible skyscraper craters, wind, and `1P VS CPU` / `2P DUEL` modes.
2. **Synth Simon** *(FM-1)* — FM audio-visual memory game synced to physical key LEDs (with dim glow landmarks); Classic (`C4, E4, G4, C5`) & Maestro (`C4..B4`) modes.
3. **Synth Hero** *(FM-1)* — Guitar Hero-style rhythm game synced to the OutRun MIDI tracks! **BASE** mode (7 white keys `C..B`) & **HIGH** mode (12 chromatic keys including `#`/`b`), ±150 ms latency calibration (`EDIT`/`FX` from title), and end-of-song accuracy/combo results.
4. **2048** *(Puzzle)* — Cozy 4×4 tile-sliding puzzle with pentatonic merge SFX, 5-digit high score, and endless mode past 2048.
5. **Tetris** *(Puzzle)* — Classic 10×20 board, all 7 tetrominoes with wall kicks, NEXT preview, **Korobeiniki 2-voice chiptune BGM** (`FX` toggles music), 2× fast drop (`D` / `F` / `SEL` / `REC`).
6. **OutRun** *(Arcade)* — Pseudo-3D raster road racer with progressive checkpoint scenery (Afternoon → Sunset → Synthwave Dusk → Desert Dawn), palm trees, traffic car, and full-length **Magical Sound Shower / Passing Breeze / Splash Wave** on Audio Engine v3 (7 dynamic YM2151 FM patches + 8-piece 80s PCM drum kit; `FX` cycles radio from title screen or mid-race).
7. **Arkanoid** *(Arcade)* — 5×9 colored bricks, smooth Q8 fixed-point physics, **rotary paddle control via `KNOB1` / `SELECT`**, 3 lives, level progression.
8. **Galaga** *(Arcade)* — Scrolling starfield, swaying alien formation, dive-bombers, twin-laser starfighter.
9. **Frogger** *(Arcade)* — Classic 13-row road & river crossing with 5 home lilypads.
10. **Circus Charlie** *(Arcade)* — Ride the lion through flaming hoops and over fire pots to the 100m podium, with circus march BGM (`FX` toggles music).
11. **Dino Run** *(Arcade)* — Chrome offline T-Rex runner with jumping, ducking, cacti, pterodactyls, and day/night cycles.
12. **Flappy Bird** *(Arcade)* — Classic pipe-dodging flyer with pentatonic synth notes on every flap.
13. **Snake** *(Maze)* — 19×17 grid, directional eyes, progressive speed, chiptune SFX, persistent high score and full-board victory.
14. **Pac-Man** *(Maze)* — 19×19 maze, dots, blinking power pellets, 4 colored ghosts.
15. **Lady Bug** *(Maze)* — 15×15 maze with green rotating doors that flip 90° to trap pursuing bugs, plus flowers, hearts, and skulls.
16. **Dig Dug** *(Maze)* — Dig underground tunnels, drop rocks on enemies, and pump them up with `F` / `REC`.

High scores are saved to flash (`STORE_MAGIC = "SNK1"`) after Game Over or **`HOME`** once audio is quiet. Wait at the menu before powering off. Press **`HOME`** from any game to return to the Arcade menu.

## Controls

| Context | Input | Action |
| --- | --- | --- |
| **Menu** | `OCT−` / `OCT+` / `KNOB2` / `C`–`E` | Switch category tab (`ALL`, `ARCADE`, `MAZE`, `PUZZLE`, `FM-1`) |
| **Menu** | `EDIT` (`PARA` on SMK-37) | Open global settings |
| **Menu** | `KNOB1` / `SELECT` / `ENV`–`SEL` / `C#`–`D` | Select game |
| **Menu** | `PLAY` / `REC` / `F` (`ARP` for random) | Launch game |
| **Gorillas** | `KNOB1` / `C`–`E` / `OCT−`–`OCT+` | Adjust angle (`5°..85°`) |
| **Gorillas** | `KNOB2` / `C#`–`D` / `ENV`–`SEL` | Adjust power (`15..99`) |
| **Gorillas** | `PLAY` / `REC` / `F` | Throw banana |
| **Synth Simon** | `C4, E4, G4, C5` (Classic) / `C4..B4` (Maestro) | Repeat LED + FM sequence |
| **Synth Hero** | `EDIT` / `FX` (from title) | Open ±150 ms latency calibration (`REC` resets to 0 ms) |
| **2048** | `C` / `E` / `C#`–`D#` / `D` (or `OCT` / `ENV` / `SEL`) | Slide tiles |
| **Snake** | `C` / `D` / `E` / `C#`–`D#` | Left / Down / Right / Up |
| **Snake** | `KNOB1` / `SELECT` | Turn left / right (90°) |
| **Tetris** | `C` / `E` / `D` | Move Left / Right / Soft Drop |
| **Tetris** | `C#`–`D#` / `KNOB1` | Rotate |
| **Tetris** | `F` / `REC` | 2× fast drop |
| **Tetris** | `FX` | Toggle BGM (Korobeiniki) |
| **Arkanoid** | `KNOB1` / `SELECT` (or `C`/`E`) | Move paddle |
| **Arkanoid** | `PLAY` / `C#` / `F` | Launch ball / Pause |
| **Any game** | `HOME` | Return to Arcade menu |

## Per-Game LED Map

Active buttons and piano keys light up automatically from each game's descriptor (`arcade_set_leds` in `firmware/src/arcade_common.h`; `PLAY` lights up while a game is running, and `HOME` lights up in every game to return to the menu). This map applies to FM-1; SMK-37 has button and pad LEDs but no piano key LEDs.

| Screen | Lit Buttons (besides `PLAY` / `HOME`) | Lit Piano Keys |
| --- | --- | --- |
| **Menu** | `OCT−`, `OCT+`, `ENV`, `SEL`, `ARP`, `REC`, `EDIT` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **Gorillas** | `OCT−`, `OCT+`, `ENV`, `SEL`, `REC`, `FX` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **Synth Simon** | `OCT−`, `OCT+`, `REC` | Dynamic dim glow (`C4, E4, G4, C5` or `C4..B4`) + bright active note flash |
| **Synth Hero** | `OCT−`, `OCT+` | All white keys `C..B` (`C4..B4`, `C5..G5`) |
| **2048** | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| **Tetris** | `OCT−`, `OCT+`, `ENV`, `SEL`, `FX`, `REC` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **OutRun** | `OCT−`, `OCT+`, `ENV`, `SEL`, `FX` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **Arkanoid** | `OCT−`, `OCT+` | `C`, `C#`, `D#`, `E`, `F` |
| **Galaga** | `OCT−`, `OCT+`, `ENV` | `C`, `C#`, `D#`, `E`, `F` |
| **Frogger** | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| **Circus Charlie** | `OCT−`, `OCT+`, `ENV`, `FX` | `C`, `C#`, `D#`, `E`, `F` |
| **Dino Run** | `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **Flappy Bird** | `ENV` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **Snake** | `OCT−`, `OCT+`, `ENV`, `SEL`, `FX`, `LFO` | `C`, `C#`, `D`, `D#`, `E` |
| **Pac-Man** | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| **Lady Bug** | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| **Dig Dug** | `OCT−`, `OCT+`, `ENV`, `SEL`, `REC` | `C`, `C#`, `D`, `D#`, `E`, `F` |

## Build

Requires Docker (on macOS/Windows) or Linux x86-64, the pinned JieLi toolchain (`./tools/get_toolchain.sh`), and `fw-AC79_AIoT_SDK` (see [build dependencies](docs/BUILD-DEPS.md)):

```sh
JIELI_TOOLCHAIN="$HOME/.jieli/toolchain" AC79_SDK="$HOME/fw-AC79_AIoT_SDK" ./build.sh --release 0.13.0
```

Output package: `build/cozy-fm1-games-0.13.0.fwsc` (identity `FM-1_02701300`). See [SMK-37 builds](docs/SMK37.md) for the other model variants.

## Development and verification

**GasKB level: Production.** Track planned changes in [GitHub Issues](https://github.com/gaskb/cozy-fm1-games/issues), estimate them with `abeti::N` (Fibonacci), and use a topic branch with tested, atomic commits in the form `[TYPE] [#N] - Description`. Keep the original commit history. Follow [the embedded rules](docs/RULES.md) for memory, integer arithmetic and audio timing.

Run the native simulator on macOS or Linux using a C compiler, Python 3 and Pillow (no JieLi toolchain or Docker needed for these host tests):

```sh
python3 -m pip install Pillow
sh tests/run_host.sh
BOARD=smk37 sh tests/run_host.sh
sh tests/run_score_tests.sh
sh tests/run_hero_tests.sh
sh tests/run_arcade_tests.sh
sh tests/run_score_limit_tests.sh
sh tests/run_prefs_tests.sh
sh tests/run_flash_journal_tests.sh
sh tests/run_outrun_tests.sh
```

The simulator saves screens and audio under `build/host/`. The timing suite uses a synthetic event fixture; the arcade suite runs deterministic game-state assertions. The full package/OTA test suite runs after building all model packages (FM-1 last): `sh tests/run_tests.sh`.

Release from the reviewed commit using a Semantic Versioning tag `vX.Y.Z`; the tag supplies the build version and package identity. Update both language versions of README and changelog, verify host and package tests, and request an independent review. The [release workflow](.github/workflows/release.yml) builds all four packages, runs host/OTA checks and publishes SHA-256 checksums plus provenance attestations. Keep the previous matching release available for recovery. A physical-device smoke test should verify startup, menu, keyboard/knobs, an update and saved scores; record any checks that could not be performed.

## Credits & License

- Built on [Dinghy](https://github.com/zvenson/dinghy) by zvenson, based on [Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita / Hügelton Instruments) and [SLOOP](https://github.com/isod89/sloop-fm1) (isod89).
- Licensed under **GPL-3.0-only** — see [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md).

## Support

Cozy FM-1 Games is free and open-source. If you enjoy it on your FM-1, feel free to [buy me a coffee on Ko-fi](https://ko-fi.com/gaskb) ☕!
