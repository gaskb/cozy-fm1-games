# Cozy FM-1 Games (`cozy-fm1-games`)

[English](README.md) | Italiano

[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support-orange?style=flat&logo=kofi)](https://ko-fi.com/gaskb)

Firmware Arcade & Synth con 16 giochi per il sintetizzatore tascabile **M-VAVE FM-1**, basato su [Dinghy](https://github.com/zvenson/dinghy) (piattaforma Felucca / SLOOP).

![FM-1 Arcade su hardware reale](photos/fm1-arcade-demo.gif)

## Su hardware reale

| Menu Arcade | Titolo OutRun | Partita OutRun |
| :---: | :---: | :---: |
| ![Menu](photos/menu.gif) | ![Titolo OutRun](photos/outrun-title.gif) | ![Partita OutRun](photos/outrun-play.gif) |

## Novità della `v0.13.0`

- **Calibrazione latenza e risultati di fine brano in Synth Hero**: compensazione latenza configurabile ±150 ms (`EDIT` o `FX` dal titolo di Synth Hero: regolazione manuale ±5 ms o tap sul battito, persistita nei blob journaled `2`/`3` con reset su `REC`) e schermata risultati di fine brano con punteggio, accuratezza, colpi/errori, combo massima, nuovo record e replay rapido.
- **Scenario progressivo di OutRun**: atmosfera interpolata in fixed-point che evolve fluidamente ai checkpoint (Pomeriggio Costiero → Tramonto Dorato → Crepuscolo Synthwave → Alba nel Deserto), con sole che scende, palette cangianti di cielo/montagne/palme/erba, accenti procedurali a bordo strada e stato preservato tra pausa e reset.
- **UI unificata e suggerimenti comandi per modello**: banner uniformi di Pausa e Game Over ed etichette controlli specifiche per FM-1 e SMK-37 (`HOME`/`PATCH`, `EDIT`/`PARA`, `KNOB1`/`K5`, `KNOB2`/`K6` e indicazioni visive SMK-37 in Synth Simon) su tutti i 16 giochi.
- Test host dual-board per calibrazione/risultati di Synth Hero (`tests/hero_timing_test.c`) e scenario progressivo di OutRun (`tests/outrun_scenery_test.c`), integrati in PR CI e ASan/UBSan.
- Identità pacchetti: `FM-1_02701300`, `SMK-37 Pro_0270130`, `SMK-37 Elite_0270130`, `MKE-P37_0270130`.

## Principali novità della `v0.12.0`

- **Persistenza flash resistente a interruzioni**: journal a doppia copia (`firmware/src/arcade_flash_journal.h`) che salva prima copie validate in `blob 6` (punteggi) e `blob 1` (preferenze) prima di aggiornare i record compatibili `v0.11.x`, verificato con test di fault-injection NOR su entrambe le schede ([guida recovery flash](docs/FLASH-RECOVERY.md)).
- **PR CI e validazione esatta dei pacchetti release**: workflow CI automatico su PR/push (`.github/workflows/ci.yml`) con controlli HAL/MMIO, regressioni host dual-board e ASan + UBSan; identità release deterministiche (`tools/release_id.py`) e verifica pre-upload dei 4 pacchetti `.fwsc` e `SHA256SUMS` (`tools/validate_release.py`).
- **Dipendenze di build riproducibili e audit licenze**: pinning di SDK JieLi, toolchain e digest Python (`tools/build_deps.json`, [note dipendenze di build](docs/BUILD-DEPS.md)) e inventario completo di asset/licenze in [LICENSING.md](LICENSING.md).
- Identità pacchetti: `FM-1_02701200`, `SMK-37 Pro_0270120`, `SMK-37 Elite_0270120`, `MKE-P37_0270120`.

## Principali novità della `v0.11.1`

- **OutRun** applica la stazione scelta durante la pausa alla ripresa, incluso OFF, e conserva il clock quando la stazione resta la stessa.
- **Pac-Man** registra immediatamente i bonus di fine livello e dei fantasmi vulnerabili.
- **Snake** posiziona il cibo solo nelle celle libere e celebra il completamento della griglia con una schermata di vittoria.
- **Tutti i 16 giochi** usano punteggi saturati (massimo 65535) e visualizzazione a cinque cifre, con compatibilità dei record v2. Checkpoint di OutRun e traguardi di Dino continuano oltre il limite del punteggio visualizzato.
- Test automatici dei limiti dei punteggi e dei layout HUD per tutti i 16 giochi sulle due configurazioni host. Identità del pacchetto: `FM-1_02701101`.

## Principali novità della `v0.11.0`

- **SETTINGS globali persistenti** dal menu Arcade (`EDIT`), con livelli e mute indipendenti di musica ed effetti, scelta dell'encoder e intensità dei LED su FM-1.
- Memorizzazione dell'ultima categoria; ripristino delle impostazioni e azzeramento dei record con conferma esplicita. Le preferenze usano un record flash separato e versionato, mantenendo il formato dei punteggi attuale.
- Nuovi test automatici per preferenze, mixer, conferme, validazione e tentativi flash sugli host FM-1 e SMK-37.
- Identità del pacchetto: `FM-1_02701100`.

## Impostazioni globali

![Schermata impostazioni, simulatore host](docs/settings.png)

Dal menu Arcade premi **`EDIT`** (`PARA` su SMK-37). Ruota `KNOB1`/`SELECT` o usa `ENV`/`SEL` per scegliere la riga; ruota `KNOB2` o premi `OCT−`/`OCT+` per cambiare il valore. Anche `C`/`E` varia il valore e `C#`–`D#`/`D` sposta la selezione su/giù. `PLAY` alterna le opzioni o apre una conferma, `HOME` salva e torna al menu.

| Impostazione | Funzione |
| --- | --- |
| MUSIC / SFX | Attiva o disattiva indipendentemente i canali; la temporizzazione di Synth Hero continua anche con musica muta. |
| MUSIC LEVEL / SFX LEVEL | 0–100%, in scatti del 10%; la manopola master fisica controlla ancora il volume finale. |
| ROTARY INPUT | `BOTH` (predefinito), `KNOB1` oppure `SELECT` per l'input rotativo dei giochi. Menu, impostazioni, tasti e pulsanti restano disponibili. |
| LED LEVEL | Solo FM-1: `NORMAL` o `DIM` (un frame di scansione LED attivo ogni quattro; i landmark luminosi restano visibili). |
| RESET DEFAULTS | Ripristina livelli, toggle, controlli, LED e categoria del menu, preservando i record. |
| CLEAR RECORDS | Azzera tutti i record. La conferma parte da `NO`; scegli `YES` e premi `PLAY` per confermare. `HOME` annulla. |

SMK-37 Pro, Elite e MKE-P37 hanno LED sui pulsanti/pad senza un controllo di intensità globale esposto, quindi la riga LED viene omessa. Su questi modelli `SELECT` corrisponde a K2, `KNOB1` a K5 e `KNOB2` a K6; le [note sui modelli](docs/SMK37.md) descrivono i comandi.

Le modifiche si applicano subito in RAM. All'uscita dalle impostazioni il firmware salva quando l'audio si è esaurito. L'ultima categoria viene salvata dopo cinque secondi di inattività nel menu Arcade. Attendi che `SAVING` scompaia prima di spegnere; `SAVE ERROR` indica che i tentativi sono esauriti. Apri le impostazioni e torna con `HOME` per riprovare. Dalla `v0.12.0`, punteggi (`SETTINGS_AT` + `blob 6`), preferenze (`blob 0` + `blob 1`) e calibrazione di Synth Hero (`blob 2` + `blob 3`) usano un journal flash a doppia copia resistente a cadute di corrente, così una scrittura interrotta ripristina automaticamente il backup validato mantenendo la compatibilità con `v0.11.x`; vedi le [note di recovery flash](docs/FLASH-RECOVERY.md).

## Principali novità della `v0.10.2`

- **Synth Hero** usa il clock in campioni del motore audio per temporizzazione e punteggio, con un anticipo visivo di 1,4 secondi. La pausa congela musica e note; la ripresa continua dallo stesso punto. Entrambe le difficoltà usano finestre di 120 ms per PERFECT e 250 ms per GOOD, indipendenti dai ritardi di disegno.
- **Test arcade di regressione** per categorie, avvio, partita e ritorno HOME di tutti i 16 giochi, oltre a meccaniche e casi limite mirati, sulle configurazioni host FM-1 e SMK-37.
- **2048** rileva correttamente una griglia bloccata con le tessere al valore massimo rappresentabile e mostra Game Over.
- Identità del pacchetto: `FM-1_02701002`.

## Principali novità della `v0.10.1`

- Conservazione dei 13 record della v0.9.5 durante l'aggiornamento, se il vecchio salvataggio è ancora disponibile. I record della v0.10.0 mantengono lo stesso formato.
- Salvataggio al Game Over o con HOME dopo la coda audio. In caso di errore i record restano in RAM, con un massimo di tre tentativi per richiesta.
- Simulatore host nativo su macOS e test automatici per migrazione e tentativi di salvataggio su entrambe le configurazioni.
- Documentazione utente e delle release bilingue. Identità del pacchetto: `FM-1_02701001`.

## Installazione e recupero

Scarica il pacchetto per il modello esatto dalla [release più recente](https://github.com/gaskb/cozy-fm1-games/releases/latest). I firmware sono disponibili anche tramite [The Firmware Hub](https://thefirmwarehub.com/).

| Modello | Pacchetto v0.13.0 |
| --- | --- |
| FM-1 | `cozy-fm1-games-0.13.0.fwsc` |
| SMK-37 Pro | `cozy-fm1-games-0.13.0-smk37.fwsc` |
| SMK-37 Elite | `cozy-fm1-games-0.13.0-smk37-elite.fwsc` |
| MKE-P37 | `cozy-fm1-games-0.13.0-smk37-mke.fwsc` |

Collega la tastiera via USB e segui l'installazione di Firmware Hub. In alternativa, da questo repository con Python 3 e le dipendenze MIDI:

```sh
python3 -m pip install mido python-rtmidi
python3 tools/fm1_install.py --info
python3 tools/fm1_install.py PATH_TO_MODEL_PACKAGE.fwsc
```

L'installer verifica il modello del dispositivo. Mantieni il collegamento USB fino al termine. Se l'installazione viene interrotta e il dispositivo resta in modalità aggiornamento, ricollega il cavo USB e ripeti l'installazione con lo stesso pacchetto. Su FM-1, tieni premuto **OCT−** all'accensione per accedere al recupero USB. Consulta i [dettagli di recupero](docs/RULES.md#when-it-crashes), le [note di recovery flash](docs/FLASH-RECOVERY.md) e le [note sui modelli SMK-37](docs/SMK37.md). Per tornare alla versione precedente usa il pacchetto corrispondente della [v0.12.0](https://github.com/gaskb/cozy-fm1-games/releases/tag/v0.12.0); `v0.13.0` mantiene gli stessi formati dei record e delle preferenze di `v0.11.x`/`v0.12.0`. Tornare a un'altra famiglia firmware o a un formato precedente può azzerare i record. I record già sovrascritti dalla v0.10.0 non sono recuperabili tramite migrazione.

## Principali novità della `v0.10.0`

- **Audio Engine v3** (`arcade_audio.h`, `arcade_drums_pcm.h`, `outrun_bgm.h`): colonna sonora completa di OutRun, radio anche dalla schermata iniziale e ripresa dopo la pausa. Otto percussioni PCM arcade anni '80, mixer stereo a 22,05 kHz e sette timbri FM ispirati a YM2151 con Program Change MIDI, ADSR, tre operatori e Pitch Bend.
- **Menu a cinque categorie** (`ALL`, `ARCADE`, `MAZE`, `PUZZLE`, `FM-1`): cinque righe visibili, scrollbar proporzionale, selezione tramite `OCT−`/`OCT+`, `KNOB2` o `C`/`E`, scorrimento multi-scatto e avvio casuale con `ARP`.
- **Tre nuovi giochi**: Gorillas con due manopole, Synth Simon con LED dei tasti e 2048 con audio pentatonico per le fusioni.
- **Architettura e affidabilità flash**: registro unificato `game_desc_t`, input `arcade_input_t`, 32 slot di record (`version = 2`) e scritture differite.
- Identità pacchetto: `FM-1_02701000`.

Consulta [CHANGELOG.it.md](CHANGELOG.it.md) per tutte le versioni.

## Giochi inclusi

1. **Gorillas** *(FM-1)* — Duello di artiglieria, `KNOB1` per angolo e `KNOB2` per potenza, crateri, vento, modalità `1P VS CPU` e `2P DUEL`.
2. **Synth Simon** *(FM-1)* — Memoria audiovisiva FM con LED dei tasti, modalità Classic (`C4, E4, G4, C5`) e Maestro (`C4..B4`).
3. **Synth Hero** *(FM-1)* — Gioco ritmico con modalità BASE (7 tasti bianchi) e HIGH (12 tasti cromatici), calibrazione latenza ±150 ms (`EDIT`/`FX` dal titolo) e schermata risultati con accuratezza e combo.
4. **2048** *(Puzzle)* — Griglia 4×4, suoni pentatonici, record a cinque cifre e modalità infinita.
5. **Tetris** *(Puzzle)* — Griglia 10×20, sette tetramini, wall kick, anteprima NEXT, musica chiptune a due voci (`FX`), caduta accelerata 2×.
6. **OutRun** *(Arcade)* — Strada pseudo-3D con scenari progressivi ai checkpoint (Pomeriggio → Tramonto → Crepuscolo Synthwave → Alba nel Deserto), palme, traffico e radio completa con Audio Engine v3 (`FX` cambia stazione).
7. **Arkanoid** *(Arcade)* — 5×9 mattoncini colorati, fisica a virgola fissa Q8, racchetta con `KNOB1`/`SELECT`, tre vite e livelli.
8. **Galaga** *(Arcade)* — Stelle in scorrimento, formazione aliena, attacchi in picchiata e astronave a doppio laser.
9. **Frogger** *(Arcade)* — Attraversamento di strada e fiume in 13 righe, cinque ninfee di arrivo.
10. **Circus Charlie** *(Arcade)* — Salta con il leone attraverso cerchi di fuoco e sopra bracieri fino al podio dei 100 m, musica attivabile con `FX`.
11. **Dino Run** *(Arcade)* — Corsa del T-Rex con salti, abbassamenti, cactus, pterodattili e ciclo giorno/notte.
12. **Flappy Bird** *(Arcade)* — Schiva i tubi, con note pentatoniche ad ogni battito d'ali.
13. **Snake** *(Maze)* — Griglia 19×17, occhi direzionali, velocità crescente, effetti chiptune, record persistente e vittoria a griglia piena.
14. **Pac-Man** *(Maze)* — Labirinto 19×19, pallini, power pellet lampeggianti e quattro fantasmi colorati.
15. **Lady Bug** *(Maze)* — Labirinto 15×15 con porte girevoli a 90°, fiori, cuori e teschi.
16. **Dig Dug** *(Maze)* — Scava tunnel, fai cadere rocce e gonfia i nemici con `F`/`REC`.

I record vengono salvati in flash (`STORE_MAGIC = "SNK1"`) dopo Game Over o **`HOME`** quando l'audio si è esaurito. Attendi nel menu prima di spegnere. Premi **`HOME`** da qualsiasi gioco per tornare al menu.

## Comandi

| Contesto | Input | Azione |
| --- | --- | --- |
| **Menu** | `OCT−` / `OCT+` / `KNOB2` / `C`–`E` | Seleziona categoria (`ALL`, `ARCADE`, `MAZE`, `PUZZLE`, `FM-1`) |
| **Menu** | `EDIT` (`PARA` su SMK-37) | Apri impostazioni globali |
| **Menu** | `KNOB1` / `SELECT` / `ENV`–`SEL` / `C#`–`D` | Seleziona gioco |
| **Menu** | `PLAY` / `REC` / `F` (`ARP` casuale) | Avvia gioco |
| **Gorillas** | `KNOB1` / `C`–`E` / `OCT−`–`OCT+` | Regola angolo (`5°..85°`) |
| **Gorillas** | `KNOB2` / `C#`–`D` / `ENV`–`SEL` | Regola potenza (`15..99`) |
| **Gorillas** | `PLAY` / `REC` / `F` | Lancia banana |
| **Synth Simon** | `C4, E4, G4, C5` (Classic) / `C4..B4` (Maestro) | Ripeti la sequenza LED e FM |
| **Synth Hero** | `EDIT` / `FX` (dal titolo) | Apri calibrazione latenza ±150 ms (`REC` azzera a 0 ms) |
| **2048** | `C` / `E` / `C#`–`D#` / `D` (oppure `OCT` / `ENV` / `SEL`) | Sposta tessere |
| **Snake** | `C` / `D` / `E` / `C#`–`D#` | Sinistra / Giù / Destra / Su |
| **Snake** | `KNOB1` / `SELECT` | Ruota a sinistra/destra (90°) |
| **Tetris** | `C` / `E` / `D` | Sinistra / Destra / Caduta accelerata |
| **Tetris** | `C#`–`D#` / `KNOB1` | Ruota |
| **Tetris** | `F` / `REC` | Caduta accelerata 2× |
| **Tetris** | `FX` | Attiva/disattiva musica |
| **Arkanoid** | `KNOB1` / `SELECT` (o `C`/`E`) | Muovi racchetta |
| **Arkanoid** | `PLAY` / `C#` / `F` | Lancia pallina / pausa |
| **Qualsiasi gioco** | `HOME` | Torna al menu Arcade |

## Mappa LED per gioco

I pulsanti e i tasti attivi vengono illuminati secondo il descrittore del gioco (`arcade_set_leds` in `firmware/src/arcade_common.h`). `PLAY` si illumina durante la partita e `HOME` in ogni gioco. La seguente mappa riguarda FM-1; SMK-37 ha LED sui pulsanti e pad, senza illuminazione dei tasti del piano.

| Schermata | Pulsanti illuminati (oltre a `PLAY`/`HOME`) | Tasti illuminati |
| --- | --- | --- |
| Menu | `OCT−`, `OCT+`, `ENV`, `SEL`, `ARP`, `REC`, `EDIT` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| Gorillas | `OCT−`, `OCT+`, `ENV`, `SEL`, `REC`, `FX` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| Synth Simon | `OCT−`, `OCT+`, `REC` | Luce tenue su `C4, E4, G4, C5` o `C4..B4`, flash sulla nota attiva |
| Synth Hero | `OCT−`, `OCT+` | Tasti bianchi `C..B` (`C4..B4`, `C5..G5`) |
| 2048 | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| Tetris | `OCT−`, `OCT+`, `ENV`, `SEL`, `FX`, `REC` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| OutRun | `OCT−`, `OCT+`, `ENV`, `SEL`, `FX` | `C`, `C#`, `D`, `D#`, `E`, `F` |
| Arkanoid | `OCT−`, `OCT+` | `C`, `C#`, `D#`, `E`, `F` |
| Galaga | `OCT−`, `OCT+`, `ENV` | `C`, `C#`, `D#`, `E`, `F` |
| Frogger | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| Circus Charlie | `OCT−`, `OCT+`, `ENV`, `FX` | `C`, `C#`, `D#`, `E`, `F` |
| Dino Run | `ENV`, `SEL` | `C`, `C#`, `D#`, `E`, `F` |
| Flappy Bird | `ENV` | `C`, `C#`, `D#`, `E`, `F` |
| Snake | `OCT−`, `OCT+`, `ENV`, `SEL`, `FX`, `LFO` | `C`, `C#`, `D`, `D#`, `E` |
| Pac-Man | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| Lady Bug | `OCT−`, `OCT+`, `ENV`, `SEL` | `C`, `C#`, `D`, `D#`, `E` |
| Dig Dug | `OCT−`, `OCT+`, `ENV`, `SEL`, `REC` | `C`, `C#`, `D`, `D#`, `E`, `F` |

## Build

Richiede Docker (macOS/Windows) o Linux x86-64, la toolchain JieLi pinnata (`./tools/get_toolchain.sh`) e `fw-AC79_AIoT_SDK` (vedi [dipendenze di build](docs/BUILD-DEPS.md)).

```sh
JIELI_TOOLCHAIN="$HOME/.jieli/toolchain" AC79_SDK="$HOME/fw-AC79_AIoT_SDK" ./build.sh --release 0.13.0
```

Pacchetto prodotto: `build/cozy-fm1-games-0.13.0.fwsc` (identità `FM-1_02701300`). Consulta le [build SMK-37](docs/SMK37.md) per gli altri modelli.

## Sviluppo e verifica

**Livello GasKB: Production.** Le [GitHub Issues](https://github.com/gaskb/cozy-fm1-games/issues) costituiscono il backlog con stime `abeti::N` (Fibonacci). Lavora su branch dedicati, con commit atomici e verificati nel formato `[TIPO] [#N] - Descrizione`. Preserva la storia dei singoli commit. Segui le [regole embedded](docs/RULES.md) per memoria, aritmetica intera e temporizzazione audio.

Il simulatore nativo macOS/Linux richiede un compilatore C, Python 3 e Pillow (per questi test non servono la toolchain JieLi o Docker).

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

Il simulatore salva schermate e audio in `build/host/`. I test di temporizzazione usano eventi sintetici e quelli arcade verificano lo stato dei giochi in modo deterministico. La suite completa di test dei pacchetti e dell'aggiornamento OTA va eseguita dopo aver compilato tutti i modelli (FM-1 per ultimo): `sh tests/run_tests.sh`.

Rilascia dal commit verificato con un tag Semantic Versioning `vX.Y.Z`, che determina la versione e l'identità del pacchetto. Aggiorna README e changelog in entrambe le lingue, verifica i test host e dei pacchetti e richiedi una review indipendente. Il [workflow di release](.github/workflows/release.yml) compila i quattro pacchetti, verifica host e OTA e pubblica checksum SHA-256 e attestazioni di provenienza. Conserva la versione precedente per il recupero. Lo smoke test su hardware verifica avvio, menu, tastiera/manopole, aggiornamento e record; documenta le verifiche che non è stato possibile effettuare.

## Crediti e licenza

- Basato su [Dinghy](https://github.com/zvenson/dinghy) di zvenson, derivato da [Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita / Hügelton Instruments) e [SLOOP](https://github.com/isod89/sloop-fm1) (isod89).
- Licenza **GPL-3.0-only**, vedi [LICENSE](LICENSE) e [LICENSING.md](LICENSING.md).

## Supporto

Cozy FM-1 Games è gratuito e open source. Se lo apprezzi sul tuo FM-1, sentiti libero di [offrirmi un caffè su Ko-fi](https://ko-fi.com/gaskb) ☕!
