# Changelog

[English](CHANGELOG.md) | Italiano

Tutte le modifiche rilevanti di **Cozy FM-1 Games** sono documentate in questo file.

## [0.13.0] - 2026-12-30

### Aggiunto

- **Calibrazione latenza e risultati di fine brano in Synth Hero** ([#19](https://github.com/gaskb/cozy-fm1-games/issues/19)): compensazione latenza configurabile ±150 ms (regolazione manuale ±5 ms o tap sul battito, persistita nei blob journaled `2`/`3` con validazione range e reset) e schermata risultati di fine brano con punteggio, accuratezza, colpi/errori, combo massima, nuovo record e replay rapido.
- **Scenario progressivo di OutRun** ([#20](https://github.com/gaskb/cozy-fm1-games/issues/20)): atmosfera originale interpolata in fixed-point che evolve fluidamente a ogni checkpoint (Pomeriggio Costiero → Tramonto Dorato → Crepuscolo Synthwave → Alba nel Deserto), con sole che scende verso l'orizzonte, palette di cielo/montagne/palme/erba cangianti, accenti procedurali a bordo strada e stato preservato in pausa/reset.
- Test host dual-board per calibrazione/risultati di Synth Hero (`tests/hero_timing_test.c`) e scenario progressivo di OutRun (`tests/outrun_scenery_test.c`), integrati in PR CI e ASan/UBSan.

### Modificato

- **UI unificata e suggerimenti comandi per modello** ([#18](https://github.com/gaskb/cozy-fm1-games/issues/18)): banner uniformi di Pausa e Game Over (`arcade_draw_pause_banner`, `arcade_draw_gameover_banner`) e etichette controlli specifiche FM-1 / SMK-37 (`HOME`/`PATCH`, `EDIT`/`PARA`, `KNOB1`/`K5`, `KNOB2`/`K6`, indicazioni visive SMK-37 in Synth Simon) su tutti i 16 giochi.
- Identità pacchetti: `FM-1_02701300`, `SMK-37 Pro_0270130`, `SMK-37 Elite_0270130`, `MKE-P37_0270130`.

## [0.12.0] - 2026-12-30

### Aggiunto

- **Persistenza flash resistente a interruzioni** ([#14](https://github.com/gaskb/cozy-fm1-games/issues/14)): journal a doppia copia (`firmware/src/arcade_flash_journal.h`) che salva prima copie validate in `blob 6` (punteggi) e `blob 1` (preferenze) e poi committa il formato compatibile `v0.11.x` in `SETTINGS_AT` e `blob 0`, con test di fault-injection NOR su entrambe le schede e documentazione di recovery/rollback (`docs/FLASH-RECOVERY.md`).
- **PR CI e validazione esatta dei pacchetti release** ([#15](https://github.com/gaskb/cozy-fm1-games/issues/15)): workflow CI automatico su PR/push (`.github/workflows/ci.yml`) con controlli HAL/MMIO, regressioni host dual-board e ASan + UBSan; identità release deterministiche (`tools/release_id.py`) compatibili con `v1.0.0` e prerelease `-rcN` senza collisioni; verifica pre-upload di tutti e 4 i pacchetti `.fwsc` e `SHA256SUMS` (`tools/validate_release.py`).
- **Dipendenze di build riproducibili** ([#16](https://github.com/gaskb/cozy-fm1-games/issues/16)): pinning di commit/digest JieLi AC79 SDK, digest dei binari toolchain JieLi Linux e versioni Python/Pillow in `tools/build_deps.json` e `requirements-ci.txt`, verificati automaticamente da `tools/verify_deps.py`, `tools/build.py` e `tools/get_toolchain.sh` (`docs/BUILD-DEPS.md`).

### Modificato

- **Audit asset e licenze** ([#17](https://github.com/gaskb/cozy-fm1-games/issues/17)): inventario completo di provenienza e licenze in `LICENSING.md` e rimozione dei file logo non-GPL ereditati da Dinghy (`assets/logo.svg`, `assets/logo.png`).
- Identità pacchetti: `FM-1_02701200`, `SMK-37 Pro_0270120`, `SMK-37 Elite_0270120`, `MKE-P37_0270120`.

## [0.11.1] - 2026-12-29

### Correzioni

- **OutRun** ([#10](https://github.com/gaskb/cozy-fm1-games/issues/10)): applica la stazione scelta durante la pausa alla ripresa, incluso OFF, conservando il sequencer quando la scelta resta la stessa.
- **Pac-Man** ([#11](https://github.com/gaskb/cozy-fm1-games/issues/11)): registra immediatamente i bonus di fine livello e dei fantasmi vulnerabili, anche tornando subito con HOME.
- **Snake** ([#12](https://github.com/gaskb/cozy-fm1-games/issues/12)): selezione limitata alle celle libere e vittoria a griglia piena con nuovo tentativo, HOME e record persistente.
- **Limiti punteggi** ([#13](https://github.com/gaskb/cozy-fm1-games/issues/13)): aritmetica saturata a 65535 e visualizzazione uniforme a cinque cifre per tutti i 16 giochi, con formato record v2 invariato. Checkpoint di OutRun e traguardi di Dino proseguono indipendentemente dal limite del punteggio visualizzato.

### Novità

- Test host sulle due configurazioni per i casi corretti, i limiti dei punteggi dei 16 giochi, la larghezza degli HUD e la compatibilità dei record.

### Modifiche

- Informazioni della release e comandi di test bilingui. Identità del pacchetto: `FM-1_02701101`.

## [0.11.0] - 2026-12-29

### Novità

- **Impostazioni globali persistenti** ([#6](https://github.com/gaskb/cozy-fm1-games/issues/6)): `EDIT` dal menu apre mute e livelli indipendenti 0–100% per musica ed effetti, encoder preferito, LED NORMAL/DIM su FM-1, ripristino delle impostazioni e azzeramento dei record con conferma. Sulla famiglia SMK-37 l'intensità LED non è disponibile.
- Preferenze validate e versionate in un blob separato con CRC; conservazione del settore record v2 e ultima categoria selezionata. Scritture raggruppate e differite a silenzio, tentativi limitati e stato di salvataggio/errore nel menu.
- Test host automatici su entrambe le configurazioni per valori predefiniti, corruzione, controlli, audio indipendente, persistenza/tentativi e conferme.

### Modifiche

- Guida utente bilingue e schermata delle impostazioni. Identità del pacchetto: `FM-1_02701100`.

## [0.10.2] - 2026-12-29

### Correzioni

- **Synth Hero** ([#2](https://github.com/gaskb/cozy-fm1-games/issues/2)): movimento e giudizio sincronizzati con il contatore dei campioni audio, anticipo visivo di 1,4 secondi, posizione del sequencer e delle note preservata tra pausa e ripresa e temporizzazione continua anche con frame in ritardo e ripetizione del brano. Punteggio limitato a 65535 e visualizzato a cinque cifre.
- **2048** ([#5](https://github.com/gaskb/cozy-fm1-games/issues/5)): riconoscimento delle tessere al valore massimo non combinabili e Game Over quando non restano mosse valide.

### Novità

- Test host deterministici della temporizzazione di Synth Hero con eventi sintetici, entrambe le difficoltà, pause ripetute e ripetizione del brano.
- Test di navigazione del menu e regressione mirati per le meccaniche di tutti i 16 giochi, eseguiti in CI sulle configurazioni host FM-1 e SMK-37.

### Modifiche

- Informazioni della release e comandi di test bilingui. Identità del pacchetto: `FM-1_02701002`.

## [0.10.1] - 2026-12-29

### Correzioni

- **Record** ([#1](https://github.com/gaskb/cozy-fm1-games/issues/1)): migrazione dei record validi della v0.9.5 nel formato a 32 slot, compatibilità con v0.10.0, scritture flash differite dopo Game Over e HOME fino all'esaurimento dell'audio. In caso di errore i record restano in RAM con tentativi limitati. I record precedenti già sovrascritti non sono recuperabili.
- **Test host nativi su macOS** ([#3](https://github.com/gaskb/cozy-fm1-games/issues/3)): i buffer grandi restano nel segmento `.pool` su embedded e utilizzano la memoria normale nel simulatore. Non occorre modificare il sorgente su macOS.

### Novità

- Test automatici di migrazione, dati invalidi, silenzio audio, errori e nuovi tentativi di scrittura per le configurazioni host FM-1 e SMK-37.

### Modifiche

- README e changelog bilingui, guida all'installazione e recupero, workflow GasKB Production documentato ([#4](https://github.com/gaskb/cozy-fm1-games/issues/4)).
- Identità del pacchetto: `FM-1_02701001`.

## [0.10.0] - 2026-12-27

### Novità

- **Audio Engine v3** (`arcade_audio.h`, `arcade_drums_pcm.h`, `outrun_bgm.h`, `tools/gen_drums.py`, `tools/mid2bgm.py`):
  - Kit a 8 percussioni PCM arcade anni '80, 22,05 kHz a 8 bit, mixer stereo interpolato a sei canali, kick, snare con riverbero, clap, hi-hat chiuso/aperto, crash, tom e conga, cowbell.
  - Sette timbri FM ispirati a YM2151 (`BRASS`, `LEAD`, `BASS`, `PIANO`, `EP`, `BELL`, `PAD`) controllati da Program Change MIDI, ADSR a quattro stadi, tre operatori e Pitch Bend.
  - Colonna sonora completa di OutRun (eliminato il limite di 88 s), radio e cambio stazione `FX` dalla schermata iniziale, ripresa dopo pausa (`bgm_set_paused`).
- **Menu a cinque categorie** (`ALL`, `ARCADE`, `MAZE`, `PUZZLE`, `FM-1`), cinque righe visibili, scrollbar proporzionale, cambio categoria via `OCT−`/`OCT+`, `KNOB2`, `C`/`E`, scorrimento e selezione casuale `ARP`.
- **Gorillas**: artiglieria con due manopole, angolo e potenza, crateri, vento, sole animato, modalità `1P VS CPU` e `2P DUEL`.
- **Synth Simon**: memoria audiovisiva FM con LED a luce tenue e flash della nota attiva, Classic a quattro tasti e Maestro a sette tasti.
- **2048**: puzzle con tessere colorate, audio pentatonico, record a cinque cifre e modalità infinita.

### Modifiche

- Registro dei 16 giochi `game_desc_t` e input uniforme `arcade_input_t` con tutti gli encoder.
- Tabella di 32 record (`version = 2`) e salvataggio differito al Game Over o HOME per ridurre interruzioni audio e usura flash.
- GitHub Actions aggiornate alle versioni native Node.js 24 (`checkout@v7`, `setup-python@v7`, `upload-artifact@v7`, `attest-build-provenance@v4`, `action-gh-release@v3`).
- Correzione del buffer HUD di OutRun (`hud1[17]`), versione nel menu e portabilità `KEY_LED()` su SMK-37 (`FM-1_02701000`).

## [0.9.5] - 2026-12-26

### Modifiche

- **Audio Engine v2** (`arcade_audio.h`, `tools/mid2bgm.py`, `outrun_bgm.h`): sette voci FM polifoniche ispirate a YM2151 e cinque percussioni sintetizzate per OutRun. Lead con vibrato ritardato, basso slap, accordi di piano elettrico a tre voci e vibrafono.
- Correzione della gestione di accordi e ottave MIDI anche per Synth Hero, panning stereo, delay arcade stereo (8 KB RAM) e soft clipping.
- Musica di Tetris e Circus Charlie con lead modulato, basso FM e percussioni; effetti arcade con variazioni di intonazione e rumore filtrato (`FM-1_02700905`).

## [0.9.4] - 2026-12-12

### Correzioni

- Aggiunti i glifi `J`, `Q`, `Z` e `-` alla schermata del bootloader (`firmware/loader/ldr_screen.c`) per visualizzare correttamente `COZY-FM1` (`FM-1_02700904`).

## [0.9.3] - 2026-12-12

### Modifiche

- LED `PLAY` e `REC` accesi nel menu Arcade; avvio del gioco anche con `REC`.
- Tetris: sostituita la caduta istantanea con caduta accelerata 2× tenendo premuto `D`/`SEL` o `F`/`REC` (`FM-1_02700903`).

## [0.9.2] - 2026-12-11

### Modifiche

- **Circus Charlie**: coordinate uniformi, bracieri distanziati, cerchi di fuoco 84/72 px, bonus, traiettorie di salto, checkpoint ogni 20 m e invulnerabilità al rientro.
- **Lady Bug**: labirinto 15×15 con fiori raggiungibili, teschi aggirabili (+100 contro i nemici), porte girevoli, nemici più lenti, cuori congelanti per tre secondi e sterzata con tasto tenuto premuto.
- **Dig Dug**: tubo dell'arpione collegato di due tessere, gonfiaggio automatico con `F`/`REC`, pattugliamento più lento, occhi lampeggianti, avviso di caduta rocce di 0,9 s e rientro sicuro (`FM-1_02700902`).

## [0.9.1] - 2026-12-11

### Correzioni

- **Circus Charlie**: cerchi di fuoco più grandi (76/62 px), altezza del salto e collisioni più permissive (`FM-1_02700901`).

## [0.9] - 2026-12-11

### Novità

- **Circus Charlie**: salti con il leone attraverso cerchi e bracieri fino a 100 m, musica chiptune attivabile con `FX`.
- **Lady Bug**: labirinto 15×15 con porte a 90°, fiori, cuori e teschi.
- **Dig Dug**: tunnel, caduta di rocce e gonfiaggio dei nemici con `F`/`REC`.
- Menu a 13 giochi con LED dedicati e record a quattro cifre (`FM-1_02700900`).

## [0.8.2] - 2026-11-27

### Correzioni

- Record HUD `HI` esteso a quattro cifre in Arkanoid, Frogger, Galaga e Pac-Man (`FM-1_02700802`).

## [0.8.1] - 2026-11-27

### Modifiche

- Identità a otto cifre `FM-1_027xyyzz` (SMK-37 `*_027xyyz`) per la compatibilità con Firmware Hub (`FM-1_02700801`).

## [0.8] - 2026-11-26

### Novità

- Mappa LED per gioco (`arcade_update_leds`), con tasti e pulsanti attivi e indicatori `PLAY`/`HOME`.
- Demo su hardware reale in `photos/` e `README.md`.
- Manifest Firmware Hub (`fmhub.json`) e identità univoca `FM-1_02700800`.

## [0.7] - 2026-11-19

### Novità

- **Dino Run**: corsa del T-Rex con salti, abbassamenti, cactus, pterodattili e ciclo giorno/notte.
- **Flappy Bird**: schiva i tubi con effetti sintetizzati pentatonici.

## [0.6] - 2026-11-17

### Novità

- **Synth Hero**: gioco ritmico con modalità BASE (sette tasti bianchi) e HIGH (dodici tasti cromatici).
- **Frogger**: attraversamento di strada e fiume in 13 righe, cinque arrivi.
- **Galaga**: campo stellare, formazione aliena, nemici in picchiata e astronave a doppio laser.
- **Pac-Man**: labirinto 19×19 con pallini, power pellet e quattro fantasmi.
- Menu Arcade a otto giochi scorrevole.

## [0.5] - 2026-11-17

### Novità

- Musica di OutRun con sintesi FM a quattro voci e due operatori più percussioni sintetizzate (kick, snare, hi-hat).

### Modifiche

- Ridotto il traffico di OutRun a una vettura avversaria per una maggiore fluidità.

## [0.4] - 2026-11-17

### Novità

- **OutRun**: strada raster pseudo-3D, tramonto in parallasse, palme, checkpoint e auto sportiva.

## [0.3] - 2026-11-17

### Novità

- Menu Arcade con tre giochi e record persistenti.
- **Tetris**: griglia 10×20, wall kick, anteprima NEXT, caduta istantanea, musica chiptune a due voci.
- **Arkanoid**: 5×9 mattoncini colorati, fisica Q8 e racchetta tramite `KNOB1`/`SELECT`.

## [0.1 - 0.2] - 2026-11-17

### Novità

- Prima versione di **Snake** basata su Dinghy (`STORE_MAGIC = "SNK1"`), effetti chiptune e comandi di direzione con i tasti `C`, `D`, `E`, `C#`/`D#`.
