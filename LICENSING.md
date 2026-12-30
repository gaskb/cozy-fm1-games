# Licensing

Cozy FM-1 Games is based on Dinghy and is free software under the GNU General Public License, version 3 only (`GPL-3.0-only`, full text in
`LICENSE`). You may use, study, change and share it. If you give someone a firmware built from it, give them its
complete source under the same licence too.

## Who made what

| | |
| --- | --- |
| The platform: `firmware/hal/`, `firmware/loader/`, `crt0.S`, `app.ld`, `firmware/src/` (`usb.c`, `ota.c`, `recovery.c`, `lcd.c`, `gfx.c`, `libc.c`, `bootguard.h`, `uac_fir.h`), `tools/` | Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments ([Felucca](https://github.com/hugelton/Felucca)), with the changes of [SLOOP](https://github.com/isod89/sloop-fm1) (isod89) |
| The SMK-37 board layer: `firmware/hal/smk_input.h`, `fm1_flash_map.h`, the SMK-37 parts of `fm1_cc.h`, `fm1_flash.h`, `fm1_lcd_hw.h`, `lcd.c`, `ota.c`, `bootguard.h`, `firmware/loader/`, `tools/fm1pkg_make.py`, `tools/fm1_install.py`, `tools/build.py`; `firmware/src/smk_wheel.h`; `tests/ota_test.c`, `ldr_test.c`, `install_test.py`, `smk_wheel_test.c`, `smk_pkg_test.py` | Copyright (C) 2026 M. Geisler (genkigenki/makkuro), from [genkigenki/sloop-fm1](https://github.com/genkigenki/sloop-fm1) branch `smk37` (the reference port of the [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) kit) |
| The TRS MIDI IN `firmware/src/midi_uart.c` | Felucca's, as sloopDX carries it, with the ring read by content from Felucca [Salt] 0.9-salt14 by ChanceTheMaker (found by keremimo) |
| The update loader's screen: `firmware/loader/ldr_screen.c`, `tests/ldr_screen_test.c` | Copyright (C) 2026 zvenson (from OberVave, the Firmware Hub's look); the idea, a loader that draws, its 5 x 7 letters and the order of things from [Skiff](https://github.com/illuminus5/skiff) by illuminus5, GPL-3.0 |
| From OberVave: the storage (blobs, slots), `LCD_IDLE`, the SMK-37 wiring of `platform.c`, `store.h`, the pad event queue in `smk_input.h`, `tests/smk_flash_test.c`, `tests/run_tests.sh`, the CI workflow | Copyright (C) 2026 zvenson |
| The original Dinghy app, wiring `platform.c`, host mode `tests/` and docs | zvenson |
| Cozy FM-1 Games arcade app, game modules, arcade audio changes, menu, tests and documentation changes | Gas (gaskb), based on the upstream code credited above |

## Third-party material

| What | Origin & Licence | Where | Status |
| --- | --- | --- | --- |
| Terminus font 8×16 (`ter-u16n`), rendered into `firmware/gen/felucca_font.h` | Terminus Font — SIL OFL 1.1 | `assets/fonts/Terminus-LICENSE.txt` | Cleared |
| Loader 5×7 bitmap font in `firmware/loader/ldr_screen.c` | [Skiff](https://github.com/illuminus5/skiff) by illuminus5 — GPL-3.0 | `firmware/loader/ldr_screen.c` | Cleared |
| JieLi AC79 SDK (`uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin`), read at build time and placed in `.fwsc` packages; no SDK files are stored in this repository | JieLi Tech — Apache-2.0 | <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK> | Cleared (pinned by commit + SHA-256) |
| JieLi Linux toolchain (`pi32v2/bin/clang`, `llvm-objcopy`, etc.), used only at build time and not redistributed | JieLi Tech (`pkgman.jieliapp.com`) — vendor binary distribution | Downloaded by `tools/get_toolchain.sh` | Build-time only |

## Audio, artwork, and documentation media

| Resource | Origin & Licence | Status |
| --- | --- | --- |
| `firmware/src/arcade_drums_pcm.h` & `tools/gen_drums.py` | 100% procedurally synthesized 8-bit 22.05 kHz PCM drum one-shots (pure Python, deterministic seed) by Gas (`gaskb`) — GPL-3.0-only | Cleared |
| `firmware/src/arcade_audio.h` (YM2151-style FM synth engine, SFX, jingles) | Original C implementation by Gas (`gaskb`) — GPL-3.0-only | Cleared |
| `firmware/src/game_*.h`, `firmware/src/dinghy.c`, `firmware/src/arcade_settings_ui.h` | All game visuals, sprites, HUDs and menus are rendered procedurally in C by Gas (`gaskb`) — GPL-3.0-only | Cleared |
| `photos/card.png`, `photos/*.gif`, `docs/settings.png` | Original emulator and hardware captures produced by Gas (`gaskb`) — GPL-3.0-only | Cleared |
| `docs/screen.png` | Upstream Dinghy host emulator screenshot (zvenson) — GPL-3.0-only | Cleared |
| `firmware/src/outrun_bgm.h` (`BGM_MAGICAL`, `BGM_BREEZE`, `BGM_SPLASH`) | Converted via `tools/mid2bgm.py` from third-party *OutRun* MIDI arrangements (original compositions © Sega / Hiroshi Kawaguchi) | **Unresolved — remediation required before `v1.0.0`** |

## Project branding & logo

Upstream Dinghy ships `assets/logo.svg` and `assets/logo.png` carrying the designburg signet (Copyright © designburg, all rights reserved, not under the GPL). Because Cozy FM-1 Games is a fork, those upstream logo files have been removed from this repository so no non-GPL branding is redistributed. Firmware Hub listings use the project's own gameplay screenshot (`photos/card.png`).

## Open provenance & remediation gaps

| Gap | Impact | Remediation & Estimate |
| --- | --- | --- |
| Third-party *OutRun* MIDI arrangements in `firmware/src/outrun_bgm.h` (used by OutRun radio and Synth Hero) | Copyrighted musical compositions without a public redistribution licence | Replace all three tracks with original, licence-clean synthwave/arcade compositions and update track titles/tests before `v1.0.0` (estimate: 8 abeti; tracked in follow-up issue) |
| Dedicated Cozy FM-1 Games vector logo (optional) | None — `photos/card.png` already serves as the Firmware Hub artwork | Optional original SVG/PNG branding if desired later (estimate: 2 abeti) |

## Trademarks

"Felucca" and "Hügelton Instruments" are names of Hügelton Instruments; "M-VAVE", "FM-1", "SMK-37" and "MKE-P37" belong to their respective owners. Classic arcade game titles referenced as gameplay homages (including *OutRun*, *Tetris*, *Arkanoid*, *Galaga*, *Frogger*, *Pac-Man*, *Dig Dug*, *Lady Bug*, *Circus Charlie*, *Flappy Bird*, *Simon*, and *2048*) are trademarks of their respective owners. Cozy FM-1 Games is an independent open-source project and is not affiliated with, sponsored by, or endorsed by any of them.
