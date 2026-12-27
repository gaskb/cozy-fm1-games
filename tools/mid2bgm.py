#!/usr/bin/env python3
"""Convert OutRun MIDI files to Audio Engine v3 event streams for FM-1 Arcade.

Pure-Python Standard MIDI File parser (zero external dependencies).

Event format: bgm_ev_t { uint8_t dt; uint8_t ch; uint8_t note; uint8_t vel; }
  ch 0..6: FM note on/off (vel=0 or note=0 -> release)
           0=Lead 1, 1=Lead 2, 2=Bass, 3..5=3-voice Chord pool, 6=Bell/Pad accent
  ch 7:    80s Arcade PCM Drums:
           1=Kick, 2=Gated Snare, 3=Closed Hat/Shaker, 4=Open Hat,
           5=Low/Mid Tom, 6=Cowbell/Clave, 7=Clap/Rim, 8=Crash/Cymbal, 9=High Tom/Conga
  ch 8:    Patch Change (note=voice 0..6, vel=patch 0..6)
           0=BRASS, 1=LEAD, 2=BASS, 3=PIANO, 4=EP, 5=BELL, 6=PAD
  ch 9:    Pitch Bend (note=voice 0..6, vel=0..255, 128=center, +-2 semitones)
"""
import struct
import sys

PATCH_BRASS = 0
PATCH_LEAD  = 1
PATCH_BASS  = 2
PATCH_PIANO = 3
PATCH_EP    = 4
PATCH_BELL  = 5
PATCH_PAD   = 6


def gm_to_patch(prog, default_patch):
    if prog in (0, 1):
        return PATCH_PIANO
    if prog in (2, 3, 4, 5, 6, 7):
        return PATCH_EP
    if prog in (8, 9, 10, 11, 12, 13, 14, 15, 98, 100):
        return PATCH_BELL
    if 32 <= prog <= 39:
        return PATCH_BASS
    if prog in (56, 57, 60, 61, 62, 63):
        return PATCH_BRASS
    if prog in (80, 81, 82, 83, 84, 85, 86, 87, 90):
        return PATCH_LEAD
    if (48 <= prog <= 55) or (88 <= prog <= 99):
        return PATCH_PAD
    return default_patch


def parse_smf(path):
    """Parse a Standard MIDI File into a sorted list of (time_sec, kind, ch, d1, d2).
    kind: 0=note_off, 1=note_on, 3=prog_change, 4=pitch_bend
    """
    data = open(path, "rb").read()
    if data[:4] != b"MThd":
        raise ValueError(f"{path}: not a MIDI file")
    hlen, _fmt, ntrk, div = struct.unpack(">IHHH", data[4:14])
    pos = 8 + hlen
    raw_ev = []
    order = 0

    for _ in range(ntrk):
        if data[pos:pos + 4] != b"MTrk":
            raise ValueError(f"{path}: bad MTrk header")
        tlen = struct.unpack(">I", data[pos + 4:pos + 8])[0]
        pos += 8
        end = pos + tlen
        tick = 0
        running = 0
        while pos < end:
            v = 0
            while True:
                b = data[pos]
                pos += 1
                v = (v << 7) | (b & 0x7F)
                if not (b & 0x80):
                    break
            tick += v

            b = data[pos]
            if b & 0x80:
                status = b
                pos += 1
                if status < 0xF0:
                    running = status
            else:
                status = running

            if status == 0xFF:
                mtype = data[pos]
                pos += 1
                ln = 0
                while True:
                    c = data[pos]
                    pos += 1
                    ln = (ln << 7) | (c & 0x7F)
                    if not (c & 0x80):
                        break
                payload = data[pos:pos + ln]
                pos += ln
                if mtype == 0x51 and ln == 3:
                    tempo = (payload[0] << 16) | (payload[1] << 8) | payload[2]
                    raw_ev.append((tick, order, 2, tempo, 0, 0))
            elif status in (0xF0, 0xF7):
                ln = 0
                while True:
                    c = data[pos]
                    pos += 1
                    ln = (ln << 7) | (c & 0x7F)
                    if not (c & 0x80):
                        break
                pos += ln
            else:
                hi = status & 0xF0
                ch = status & 0x0F
                if hi == 0xC0:
                    d1 = data[pos]
                    pos += 1
                    raw_ev.append((tick, order, 3, ch, d1, 0))
                elif hi == 0xD0:
                    pos += 1
                else:
                    d1 = data[pos]
                    d2 = data[pos + 1]
                    pos += 2
                    if hi == 0x90 and d2 > 0:
                        raw_ev.append((tick, order, 1, ch, d1, min(127, d2)))
                    elif hi == 0x80 or (hi == 0x90 and d2 == 0):
                        raw_ev.append((tick, order, 0, ch, d1, 0))
                    elif hi == 0xE0:
                        val14 = (d2 << 7) | d1  # 0..16383, center 8192
                        bend_u8 = max(0, min(255, (val14 + 32) >> 6))
                        raw_ev.append((tick, order, 4, ch, bend_u8, 0))
            order += 1

    raw_ev.sort()
    tempo = 500000
    last_tick = 0
    sec = 0.0
    out = []
    for tick, _ord, kind, a, b, c in raw_ev:
        sec += ((tick - last_tick) * tempo) / (div * 1e6)
        last_tick = tick
        if kind == 2:
            tempo = a
        else:
            out.append((sec, kind, a, b, c))
    return out


def convert_midi(path, lead1_chs, lead2_chs, bass_chs, chord_chs, bell_chs, default_patches, max_sec=None):
    parsed = parse_smf(path)
    first_on = next((t for t, kind, _ch, _d1, _d2 in parsed if kind == 1), 0.0)

    # Normalize melodic & drum velocities softly per song so all 3 radio stations match in loudness
    mel_vels = [d2 for _s, k, ch, _d1, d2 in parsed if k == 1 and ch != 9]
    drm_vels = [d2 for _s, k, ch, _d1, d2 in parsed if k == 1 and ch == 9]
    mel_scale = min(1.45, max(0.82, 96.0 / (sum(mel_vels) / len(mel_vels)))) if mel_vels else 1.0
    drm_scale = min(1.50, max(0.85, 96.0 / (sum(drm_vels) / len(drm_vels)))) if drm_vels else 1.0

    # Track initial programs set at or before first_on
    init_prog = {}
    by_tick = {}
    for sec, kind, mch, d1, d2 in parsed:
        if kind == 3 and sec <= first_on + 0.005:
            init_prog[mch] = d1
            continue
        t = sec - first_on
        if t < 0.0:
            continue
        if max_sec is not None and t > max_sec:
            break
        if kind == 1:
            sc = drm_scale if mch == 9 else mel_scale
            d2 = max(1, min(127, int(round(d2 * sc))))
        tick = int(round(t * 100.0))
        by_tick.setdefault(tick, []).append((kind, mch, d1, d2))

    # Map MIDI channel -> list of target synth voices
    def target_voices(mch):
        if mch in lead1_chs: return [0]
        if mch in lead2_chs: return [1]
        if mch in bass_chs:  return [2]
        if mch in chord_chs: return [3, 4, 5]
        if mch in bell_chs:  return [6]
        return []

    voice_patch = list(default_patches)
    for mch, prog in init_prog.items():
        for v in target_voices(mch):
            voice_patch[v] = gm_to_patch(prog, default_patches[v])

    mono_held = {0: {}, 1: {}, 2: {}, 6: {}}
    mono_cur = {0: 0, 1: 0, 2: 0, 6: 0}
    chord_voices = [0, 0, 0]
    chord_age = [0, 0, 0]
    chord_held = {}
    last_bend = [128] * 7

    events = []
    last_tick = 0

    def emit(tick, ch, note, vel):
        nonlocal last_tick
        dt = max(0, tick - last_tick)
        last_tick = tick
        while dt > 255:
            events.append((255, 0xFF, 0, 0))
            dt -= 255
        events.append((dt, ch, note, vel))

    # Emit initial patches at tick 0
    for v in range(7):
        emit(0, 8, v, voice_patch[v])

    for tick in sorted(by_tick.keys()):
        items = by_tick[tick]
        drums_hit = {}
        mono_dirty = set()
        chord_dirty = False

        # Apply Program Changes and Pitch Bends before note triggers at same tick
        for kind, mch, d1, _d2 in items:
            if kind == 3:
                for v in target_voices(mch):
                    np = gm_to_patch(d1, default_patches[v])
                    if np != voice_patch[v]:
                        voice_patch[v] = np
                        emit(tick, 8, v, np)
            elif kind == 4:
                for v in target_voices(mch):
                    if abs(d1 - last_bend[v]) >= 3 or (d1 == 128 and last_bend[v] != 128):
                        last_bend[v] = d1
                        emit(tick, 9, v, d1)

        for kind, mch, note, vel in items:
            if kind not in (0, 1):
                continue
            on = (kind == 1)
            if mch == 9:
                if not on:
                    continue
                dvel = vel
                if note in (35, 36):
                    d = 1
                elif note in (38, 40):
                    d = 2
                elif note in (37, 39):
                    d = 7  # Clap / Rimshot
                elif note in (42, 44):
                    d = 3
                elif note in (54, 69, 70, 33):
                    d = 3  # Soft shaker / cabasa / maracas
                    dvel = max(24, (vel * 52) // 100)
                elif note == 46:
                    d = 4  # Open Hat
                elif note in (49, 51, 52, 53, 55, 57, 59):
                    d = 8  # Crash / Ride Cymbal
                    if note in (51, 53, 59):
                        dvel = max(32, (vel * 65) // 100)
                elif note in (41, 43, 45, 47):
                    d = 5  # Low/Mid Tom
                elif note in (48, 50, 60, 61, 62, 63, 64):
                    d = 9  # High Tom / Conga
                elif note in (56, 75, 76, 77):
                    d = 6  # 808 Cowbell / Clave
                else:
                    continue
                if d not in drums_hit or dvel > drums_hit[d]:
                    drums_hit[d] = dvel
            elif mch in lead1_chs:
                if on: mono_held[0][note] = vel
                else:  mono_held[0].pop(note, None)
                mono_dirty.add(0)
            elif mch in lead2_chs:
                if on: mono_held[1][note] = vel
                else:  mono_held[1].pop(note, None)
                mono_dirty.add(1)
            elif mch in bass_chs:
                if on: mono_held[2][note] = vel
                else:  mono_held[2].pop(note, None)
                mono_dirty.add(2)
            elif mch in chord_chs:
                if on: chord_held[note] = vel
                else:  chord_held.pop(note, None)
                chord_dirty = True
            elif mch in bell_chs:
                if on: mono_held[6][note] = vel
                else:  mono_held[6].pop(note, None)
                mono_dirty.add(6)

        for v in (0, 1, 2, 6):
            if v not in mono_dirty:
                continue
            held = mono_held[v]
            if not held:
                if mono_cur[v] != 0:
                    mono_cur[v] = 0
                    emit(tick, v, 0, 0)
            else:
                best_n = max(held.keys())
                best_v = held[best_n]
                if v == 2:
                    while best_n < 36:
                        best_n += 12
                if best_n != mono_cur[v]:
                    mono_cur[v] = best_n
                    emit(tick, v, best_n, best_v)

        if chord_dirty:
            for i in range(3):
                if chord_voices[i] != 0 and chord_voices[i] not in chord_held:
                    chord_voices[i] = 0
                    emit(tick, 3 + i, 0, 0)
            wanted = sorted(chord_held.keys())
            if len(wanted) > 3:
                wanted = [wanted[0], wanted[len(wanted) // 2], wanted[-1]]
            for n in wanted:
                if n in chord_voices:
                    continue
                slot = -1
                for i in range(3):
                    if chord_voices[i] == 0:
                        slot = i
                        break
                if slot < 0:
                    slot = min(range(3), key=lambda k: chord_age[k])
                chord_voices[slot] = n
                chord_age[slot] = tick
                emit(tick, 3 + slot, n, chord_held[n])

        for d in sorted(drums_hit.keys()):
            emit(tick, 7, d, drums_hit[d])

    # Clean ending before loop
    for v in range(7):
        emit(last_tick, v, 0, 0)
        if last_bend[v] != 128:
            emit(last_tick, 9, v, 128)
    events.append((30, 0xFF, 0, 0))
    return events


def main():
    songs = [
        (
            "BGM_MAGICAL",
            sys.argv[1],
            {1}, {3}, {0}, {2}, {4},
            [PATCH_PIANO, PATCH_LEAD, PATCH_BASS, PATCH_EP, PATCH_EP, PATCH_EP, PATCH_PAD],
        ),
        (
            "BGM_BREEZE",
            sys.argv[2],
            {3}, {4}, {0}, {1}, {2},
            [PATCH_BRASS, PATCH_LEAD, PATCH_BASS, PATCH_PIANO, PATCH_PIANO, PATCH_PIANO, PATCH_BELL],
        ),
        (
            "BGM_SPLASH",
            sys.argv[3],
            {2}, {1}, {0}, {4, 3}, {5, 6},
            [PATCH_BRASS, PATCH_LEAD, PATCH_BASS, PATCH_PAD, PATCH_PAD, PATCH_PAD, PATCH_BELL],
        ),
    ]

    out = [
        "/* Auto-generated from full OutRun MIDI files by tools/mid2bgm.py (Audio Engine v3: 7-voice FM patches + Pitch Bend + 8-kit PCM drums) */",
        "#pragma once",
        "#include <stdint.h>",
        "",
        "typedef struct { uint8_t dt; uint8_t ch; uint8_t note; uint8_t vel; } bgm_ev_t;",
        "",
    ]

    total_bytes = 0
    for sym, path, l1, l2, bs, ch, bl, dp in songs:
        evs = convert_midi(path, l1, l2, bs, ch, bl, dp, max_sec=None)
        dur = sum(e[0] for e in evs) / 100.0
        n_pc = sum(1 for e in evs if e[1] == 8)
        n_pb = sum(1 for e in evs if e[1] == 9)
        total_bytes += len(evs) * 4
        print(f"{sym}: {len(evs)} events ({len(evs)*4} B, {dur:.1f}s, PC={n_pc}, PB={n_pb})", file=sys.stderr)
        out.append(f"static const bgm_ev_t {sym}[] = {{")
        line = []
        for dt, c, note, vel in evs:
            line.append(f"{{{dt},{c},{note},{vel}}}")
            if len(line) >= 12:
                out.append("    " + ",".join(line) + ",")
                line = []
        if line:
            out.append("    " + ",".join(line) + ",")
        out.append("};")
        out.append(f"#define {sym}_LEN (sizeof({sym}) / sizeof({sym}[0]))")
        out.append("")

    print(f"Total BGM ROM: {total_bytes} bytes ({total_bytes/1024:.1f} KB)", file=sys.stderr)
    sys.stdout.write("\n".join(out))


if __name__ == "__main__":
    main()
