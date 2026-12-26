#!/usr/bin/env python3
"""Convert OutRun MIDI files to 7-voice polyphonic FM + 5-kit drum event streams for FM-1 Arcade.

Voices:
  ch 0: Lead 1 (YM2151 brass/lead, high-note priority)
  ch 1: Lead 2 (FM synth counter-melody, high-note priority)
  ch 2: Bass   (FM slap bass, upper-bass priority + sub-bass lift for small speakers)
  ch 3..5: 3-voice polyphonic FM Electric Piano / Chord pool
  ch 6: Bell / Vibraphone / Pad accent (high-note priority)
  ch 7: Drums (1=kick, 2=snare/clap, 3=closed hat, 4=open hat/crash, 5=tom/conga)
"""
import sys
import mido


def convert_midi(path, lead1_chs, lead2_chs, bass_chs, chord_chs, bell_chs, max_sec=88.0):
    mid = mido.MidiFile(path)

    # Collect raw MIDI events sorted in time (10ms ticks)
    # Each entry: (tick, kind, midi_ch, note, vel)
    raw = []
    cur_t = 0.0
    for msg in mid:
        cur_t += msg.time
        if cur_t > max_sec:
            break
        tick = int(round(cur_t * 100.0))
        if msg.type == "note_on" and msg.velocity > 0:
            raw.append((tick, 1, msg.channel, msg.note, min(127, msg.velocity)))
        elif msg.type == "note_off" or (msg.type == "note_on" and msg.velocity == 0):
            raw.append((tick, 0, msg.channel, msg.note, 0))

    # Group by tick so simultaneous notes (chords, octave bass, melody+harmony) are resolved cleanly!
    by_tick = {}
    for tick, on, mch, note, vel in raw:
        by_tick.setdefault(tick, []).append((on, mch, note, vel))

    # State for monophonic high-note-priority channels (0, 1, 2, 6)
    mono_held = {0: {}, 1: {}, 2: {}, 6: {}}
    mono_cur = {0: 0, 1: 0, 2: 0, 6: 0}

    # State for 3-voice polyphonic chord pool (voices 3, 4, 5)
    chord_voices = [0, 0, 0]       # currently playing note in voice 3+i
    chord_age = [0, 0, 0]          # tick when voice was triggered
    chord_held = {}                # note -> vel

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
                if note in (35, 36):
                    d = 1
                elif note in (38, 40, 37, 39):
                    d = 2
                elif note in (42, 44):
                    d = 3
                elif note in (46, 49, 51, 52, 53, 55, 57, 59):
                    d = 4
                elif note in (41, 43, 45, 47, 48, 50, 60, 61, 62, 63, 64):
                    d = 5
                else:
                    continue
                if d not in drums_hit or vel > drums_hit[d]:
                    drums_hit[d] = vel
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
                # Pick highest note (true melody for leads, punchy upper octave for bass!)
                best_n = max(held.keys())
                best_v = held[best_n]
                if v == 2:
                    # Lift sub-bass into audible range for FM-1 speaker & headphones
                    while best_n < 36:
                        best_n += 12
                if best_n != mono_cur[v]:
                    mono_cur[v] = best_n
                    emit(tick, v, best_n, best_v)

        # Resolve 3-voice polyphonic chord pool (voices 3, 4, 5)
        if chord_dirty:
            # Turn off any chord voice whose note is no longer held
            for i in range(3):
                if chord_voices[i] != 0 and chord_voices[i] not in chord_held:
                    chord_voices[i] = 0
                    emit(tick, 3 + i, 0, 0)
            # Trigger up to 3 currently held notes (spread: lowest, middle, highest if >3)
            wanted = sorted(chord_held.keys())
            if len(wanted) > 3:
                wanted = [wanted[0], wanted[len(wanted) // 2], wanted[-1]]
            for n in wanted:
                if n in chord_voices:
                    continue
                # Find free voice, or steal oldest voice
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

    # Clean ending
    for v in range(7):
        emit(last_tick, v, 0, 0)
    events.append((40, 0xFF, 0, 0))
    return events


def main():
    songs = [
        (
            "BGM_MAGICAL",
            sys.argv[1],
            {1},     # Lead 1: Acoustic Piano melody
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
            {5},     # Bell: High Vibes
        ),
    ]

    out = [
        "/* Auto-generated from OutRun MIDI files by tools/mid2bgm.py (7-voice FM + 5-kit drums) */",
        "#pragma once",
        "#include <stdint.h>",
        "",
        "typedef struct { uint8_t dt; uint8_t ch; uint8_t note; uint8_t vel; } bgm_ev_t;",
        "",
    ]

    total_bytes = 0
    for sym, path, l1, l2, bs, ch, bl in songs:
        evs = convert_midi(path, l1, l2, bs, ch, bl)
        total_bytes += len(evs) * 4
        print(f"{sym}: {len(evs)} events ({len(evs)*4} bytes)", file=sys.stderr)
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
