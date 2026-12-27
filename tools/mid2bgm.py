#!/usr/bin/env python3
"""Convert OutRun MIDI files to 7-voice polyphonic FM + 6-kit drum event streams for FM-1 Arcade.

Pure-Python Standard MIDI File parser (zero external dependencies).

Voices:
  ch 0: Lead 1 (YM2151 brass/lead, high-note priority)
  ch 1: Lead 2 (FM synth counter-melody, high-note priority)
  ch 2: Bass   (FM slap bass, upper-bass priority + sub-bass lift for small speakers)
  ch 3..5: 3-voice polyphonic FM Electric Piano / Chord pool
  ch 6: Bell / Vibraphone / Pad accent (high-note priority)
  ch 7: Drums (1=kick, 2=snare/clap, 3=closed hat/shaker, 4=open hat/crash, 5=tom/conga, 6=cowbell/clave)
"""
import struct
import sys


def parse_smf(path):
    """Parse a Standard MIDI File into a sorted list of (time_sec, is_on, ch, note, vel)."""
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
                if hi in (0xC0, 0xD0):
                    pos += 1
                else:
                    d1 = data[pos]
                    d2 = data[pos + 1]
                    pos += 2
                    if hi == 0x90 and d2 > 0:
                        raw_ev.append((tick, order, 1, ch, d1, min(127, d2)))
                    elif hi == 0x80 or (hi == 0x90 and d2 == 0):
                        raw_ev.append((tick, order, 0, ch, d1, 0))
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


def convert_midi(path, lead1_chs, lead2_chs, bass_chs, chord_chs, bell_chs, max_sec=None):
    parsed = parse_smf(path)
    # Trim any leading silence before the first note-on
    first_on = next((t for t, kind, _ch, _n, _v in parsed if kind == 1), 0.0)

    by_tick = {}
    for sec, on, mch, note, vel in parsed:
        t = sec - first_on
        if t < 0.0:
            continue
        if max_sec is not None and t > max_sec:
            break
        tick = int(round(t * 100.0))
        by_tick.setdefault(tick, []).append((on, mch, note, vel))

    # State for monophonic high-note-priority channels (0, 1, 2, 6)
    mono_held = {0: {}, 1: {}, 2: {}, 6: {}}
    mono_cur = {0: 0, 1: 0, 2: 0, 6: 0}

    # State for 3-voice polyphonic chord pool (voices 3, 4, 5)
    chord_voices = [0, 0, 0]
    chord_age = [0, 0, 0]
    chord_held = {}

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

    for tick in sorted(by_tick.keys()):
        items = by_tick[tick]
        drums_hit = {}
        mono_dirty = set()
        chord_dirty = False

        for on, mch, note, vel in items:
            if mch == 9:
                if not on:
                    continue
                dvel = vel
                if note in (35, 36):
                    d = 1
                elif note in (38, 40, 37, 39):
                    d = 2
                elif note in (42, 44):
                    d = 3
                elif note in (54, 69, 70, 33):  # Tambourine, Cabasa, Maracas, Click -> soft shaker
                    d = 3
                    dvel = max(24, (vel * 55) // 100)
                elif note in (46, 49, 51, 52, 53, 55, 57, 59):
                    d = 4
                elif note in (41, 43, 45, 47, 48, 50, 60, 61, 62, 63, 64):
                    d = 5
                elif note in (56, 75, 76, 77):  # Cowbell, Claves, Wood Block
                    d = 6
                else:
                    continue
                if d not in drums_hit or dvel > drums_hit[d]:
                    drums_hit[d] = dvel
            elif mch in lead1_chs:
                if on:
                    mono_held[0][note] = vel
                else:
                    mono_held[0].pop(note, None)
                mono_dirty.add(0)
            elif mch in lead2_chs:
                if on:
                    mono_held[1][note] = vel
                else:
                    mono_held[1].pop(note, None)
                mono_dirty.add(1)
            elif mch in bass_chs:
                if on:
                    mono_held[2][note] = vel
                else:
                    mono_held[2].pop(note, None)
                mono_dirty.add(2)
            elif mch in chord_chs:
                if on:
                    chord_held[note] = vel
                else:
                    chord_held.pop(note, None)
                chord_dirty = True
            elif mch in bell_chs:
                if on:
                    mono_held[6][note] = vel
                else:
                    mono_held[6].pop(note, None)
                mono_dirty.add(6)

        # Resolve monophonic channels (0, 1, 2, 6)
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

        # Resolve 3-voice polyphonic chord pool (voices 3, 4, 5)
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

        # Emit drums for this tick
        for d in sorted(drums_hit.keys()):
            emit(tick, 7, d, drums_hit[d])

    # Clean ending before loop
    for v in range(7):
        emit(last_tick, v, 0, 0)
    events.append((30, 0xFF, 0, 0))
    return events


def main():
    songs = [
        (
            "BGM_MAGICAL",
            sys.argv[1],
            {1},     # Lead 1: Piano / Synth melody
            {3},     # Lead 2: Polysynth counter-lead
            {0},     # Bass: Pick Bass
            {2},     # Chords (3-voice poly): Electric Grand / Rhodes
            {4},     # Bell/Pad: New Age Pad
        ),
        (
            "BGM_BREEZE",
            sys.argv[2],
            {3},     # Lead 1: Synth Brass 2
            {4},     # Lead 2: Saw Lead
            {0},     # Bass: Finger Bass
            {1},     # Chords (3-voice poly): Piano
            {2},     # Bell: Vibraphone
        ),
        (
            "BGM_SPLASH",
            sys.argv[3],
            {2},     # Lead 1: Synth Brass 1
            {1},     # Lead 2: Saw Lead riff
            {0},     # Bass: Synth Bass 1
            {4, 3},  # Chords (3-voice poly): Vibes + Strings
            {5, 6},  # Bell/Accent: High Vibes + Brass accent
        ),
    ]

    out = [
        "/* Auto-generated from full OutRun MIDI files by tools/mid2bgm.py (7-voice FM + 6-kit drums) */",
        "#pragma once",
        "#include <stdint.h>",
        "",
        "typedef struct { uint8_t dt; uint8_t ch; uint8_t note; uint8_t vel; } bgm_ev_t;",
        "",
    ]

    total_bytes = 0
    for sym, path, l1, l2, bs, ch, bl in songs:
        evs = convert_midi(path, l1, l2, bs, ch, bl, max_sec=None)
        dur = sum(e[0] for e in evs) / 100.0
        total_bytes += len(evs) * 4
        print(f"{sym}: {len(evs)} events ({len(evs)*4} bytes, {dur:.1f}s)", file=sys.stderr)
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
