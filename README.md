# Cozy FM-1 Games (`cozy-fm1-games`)

[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support-orange?style=flat&logo=kofi)](https://ko-fi.com/gaskb)

16-in-1 Arcade & Synth firmware for the **M-VAVE FM-1** pocket synthesizer, built on [Dinghy](https://github.com/zvenson/dinghy) (Felucca / SLOOP platform).

![FM-1 Arcade on Real Hardware](photos/fm1-arcade-demo.gif)

## On Real Hardware

| Arcade Menu | OutRun Title | OutRun Gameplay |
| :---: | :---: | :---: |
| ![Menu](photos/menu.gif) | ![OutRun Title](photos/outrun-title.gif) | ![OutRun Play](photos/outrun-play.gif) |

## What's New in `v0.10.0`

- **5-Tab Categorized Menu (`ALL`, `ARCADE`, `MAZE`, `PUZZLE`, `FM-1`)**: 5 visible rows, dynamic scrollbar, `OCT−`/`OCT+` / `KNOB2` / `C`–`E` tab switching, and `ARP` random launch.
- **3 New Games (`16-in-1`)**: **Gorillas** (dual-knob artillery with destructible skyline craters, 1P vs CPU & 2P Duel), **Synth Simon** (FM chime memory game using physical key LEDs + dim glow landmarks), and **2048** (cozy tile-sliding puzzle with pentatonic merge audio).
- **Architecture & Flash Reliability**: unified `game_desc_t` registry, full multi-encoder `arcade_input_t`, fixed 32-slot high-score storage (`version = 2`), and deferred flash writes (saved only when audio is silent on Game Over / `HOME`).
- **Audio Engine v2** (from `v0.9.5`): 7-voice YM2151-inspired polyphonic FM + 5-kit drums + stereo delay + warm FM chime SFX.

See [CHANGELOG.md](CHANGELOG.md) for the full version history.

## Games Included

1. **Gorillas** *(FM-1)* — Dual-knob artillery duel (`KNOB1` angle, `KNOB2` power), destructible skyscraper craters, wind, and `1P VS CPU` / `2P DUEL` modes.
2. **Synth Simon** *(FM-1)* — FM audio-visual memory game synced to physical key LEDs (with dim glow landmarks); Classic (`C4, E4, G4, C5`) & Maestro (`C4..B4`) modes.
3. **Synth Hero** *(FM-1)* — Guitar Hero-style rhythm game synced to the OutRun MIDI tracks! **BASE** mode (7 white keys `C..B`) & **HIGH** mode (12 chromatic keys including `#`/`b`).
4. **2048** *(Puzzle)* — Cozy 4×4 tile-sliding puzzle with pentatonic merge SFX, 5-digit high score, and endless mode past 2048.
5. **Tetris** *(Puzzle)* — Classic 10×20 board, all 7 tetrominoes with wall kicks, NEXT preview, **Korobeiniki 2-voice chiptune BGM** (`FX` toggles music), 2× fast drop (`D` / `F` / `SEL` / `REC`).
6. **OutRun** *(Arcade)* — Pseudo-3D raster road racer with sunset parallax, palm trees, traffic car, checkpoints, and **Magical Sound Shower / Passing Breeze / Splash Wave** 7-voice YM2151-style stereo FM + 5-kit drums BGM (`FX` cycles radio).
7. **Arkanoid** *(Arcade)* — 5×9 colored bricks, smooth Q8 fixed-point physics, **rotary paddle control via `KNOB1` / `SELECT`**, 3 lives, level progression.
8. **Galaga** *(Arcade)* — Scrolling starfield, swaying alien formation, dive-bombers, twin-laser starfighter.
9. **Frogger** *(Arcade)* — Classic 13-row road & river crossing with 5 home lilypads.
10. **Circus Charlie** *(Arcade)* — Ride the lion through flaming hoops and over fire pots to the 100m podium, with circus march BGM (`FX` toggles music).
11. **Dino Run** *(Arcade)* — Chrome offline T-Rex runner with jumping, ducking, cacti, pterodactyls, and day/night cycles.
12. **Flappy Bird** *(Arcade)* — Classic pipe-dodging flyer with pentatonic synth notes on every flap.
13. **Snake** *(Maze)* — 19×17 grid, directional eyes, progressive speed, chiptune SFX, persistent high score.
14. **Pac-Man** *(Maze)* — 19×19 maze, dots, blinking power pellets, 4 colored ghosts.
15. **Lady Bug** *(Maze)* — 15×15 maze with green rotating doors that flip 90° to trap pursuing bugs, plus flowers, hearts, and skulls.
16. **Dig Dug** *(Maze)* — Dig underground tunnels, drop rocks on enemies, and pump them up with `F` / `REC`.

All high scores are saved to flash (`STORE_MAGIC = "SNK1"`). Press **`HOME`** from any game to return to the Arcade menu.

## Controls

| Context | Input | Action |
| --- | --- | --- |
| **Menu** | `OCT−` / `OCT+` / `KNOB2` / `C`–`E` | Switch category tab (`ALL`, `ARCADE`, `MAZE`, `PUZZLE`, `FM-1`) |
| **Menu** | `KNOB1` / `SELECT` / `ENV`–`SEL` / `C#`–`D` | Select game |
| **Menu** | `PLAY` / `REC` / `F` (`ARP` for random) | Launch game |
| **Gorillas** | `KNOB1` / `C`–`E` / `OCT−`–`OCT+` | Adjust angle (`5°..85°`) |
| **Gorillas** | `KNOB2` / `C#`–`D` / `ENV`–`SEL` | Adjust power (`15..99`) |
| **Gorillas** | `PLAY` / `REC` / `F` | Throw banana |
| **Synth Simon** | `C4, E4, G4, C5` (Classic) / `C4..B4` (Maestro) | Repeat LED + FM sequence |
| **2048** | `C` / `E` / `C#`–`D#` / `D` (or `OCT` / `ENV` / `SEL`) | Slide tiles |
| **Snake** | `C` / `D` / `E` / `C#`–`D#` | Left / Down / Right / Up |
| **Snake** | `KNOB1` / `SELECT` | Turn left / right (90°) |
| **Tetris** | `C` / `E` / `D` | Move Left / Right / Soft Drop |
| **Tetris** | `C#`–`D#` / `KNOB1` | Rotate |
| **Tetris** | `F` / `REC` | Hard Drop |
| **Tetris** | `FX` | Toggle BGM (Korobeiniki) |
| **Arkanoid** | `KNOB1` / `SELECT` (or `C`/`E`) | Move paddle |
| **Arkanoid** | `PLAY` / `C#` / `F` | Launch ball / Pause |
| **Any game** | `HOME` | Return to Arcade menu |

## Per-Game LED Map (`v0.8`)

Starting in `v0.8`, active buttons and piano keys light up automatically to match the current screen (`arcade_update_leds` in `firmware/src/arcade_common.h`; `PLAY` lights up while a game is running, and `HOME` lights up in every game to return to the menu):

| Screen | Lit Buttons (besides `PLAY` / `HOME`) | Lit Piano Keys |
| --- | --- | --- |
| **Menu** | `ENV`, `SEL` | `C#`, `D#`, `D`, `E`, `F` |
| **Snake** | `OCT−`, `OCT+`, `ENV`, `SEL`, `FX`, `LFO` | `C`, `C#`, `D`, `D#`, `E` |
| **Tetris** | `OCT−`, `OCT+`, `ENV`, `SEL`, `FX`, `REC` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **Arkanoid** | `OCT−`, `OCT+` | `C`, `C#`, `D#`, `E`, `F` |
| **OutRun** | `OCT−`, `OCT+`, `ENV`, `SEL`, `FX` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **Synth Hero** | `OCT−`, `OCT+` | All white keys `C..B` (`C4..B4`, `C5..G5`) |
| **Frogger** | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| **Galaga** | `OCT−`, `OCT+`, `ENV` | `C`, `C#`, `D#`, `E`, `F` |
| **Pac-Man** | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| **Dino Run** | `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **Flappy Bird** | `ENV` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| **Circus Charlie** | `OCT−`, `OCT+`, `ENV`, `FX` | `C`, `C#`, `D#`, `E`, `F` |
| **Lady Bug** | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| **Dig Dug** | `OCT−`, `OCT+`, `ENV`, `SEL`, `REC` | `C`, `C#`, `D`, `D#`, `E`, `F` |

## Build

Requires Docker (on macOS/Windows) or Linux x86-64, the JieLi toolchain (`./tools/get_toolchain.sh`), and `fw-AC79_AIoT_SDK`:

```sh
JIELI_TOOLCHAIN="$HOME/.jieli/toolchain" AC79_SDK="$HOME/fw-AC79_AIoT_SDK" ./build.sh --release 0.9.5
```

Output package: `build/cozy-fm1-games-0.9.5.fwsc` (identity `FM-1_02700905`).

## Credits & License

- Built on [Dinghy](https://github.com/zvenson/dinghy) by zvenson, based on [Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita / Hügelton Instruments) and [SLOOP](https://github.com/isod89/sloop-fm1) (isod89).
- Licensed under **GPL-3.0-only** — see [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md).

## Support

Cozy FM-1 Games is free and open-source. If you enjoy it on your FM-1, feel free to [buy me a coffee on Ko-fi](https://ko-fi.com/gaskb) ☕!
