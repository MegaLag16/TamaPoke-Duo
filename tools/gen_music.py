#!/usr/bin/env python3
"""Real Game Boy music: pret/pokered audio/music/*.asm -> music.h

    python3 tools/gen_music.py

The .asm files are tracker sequences, not recordings:

    tempo 104
    duty_cycle 3
    note_type 12, 11, 3      ; length unit, volume, envelope
    octave 3
    note F#, 1

so they convert straight into (frequency, duty, volume, envelope, ms) events for
the synth in gbsynth.cpp. 15 KB of text becomes a couple of KB of note data.

FREQUENCY. audio/notes.asm holds twelve 16-bit values; the period is
65536 - value, shifted right by (octave - 1), and the Game Boy register is
2048 - period. That lands C at octave 3 on 261.6 Hz -- middle C -- which is how
the mapping was checked rather than assumed.

TEMPO is the engine's own: a note lasts length * speed * tempo / 256 frames of a
59.7 Hz screen, with `tempo` set once by Ch1 for the whole song. It was a flat
18 ms per unit here once, 2.5 times too slow, and since the envelopes ran at the
right speed every note had died away long before the next one started. Times are
rounded on the running total, so two channels never drift apart.

LOOPS go back to .mainloop, not to the top: the intro is heard once.

Source: Nintendo / Game Freak / Creatures, via the pokered disassembly. See
CREDITS.md -- the same standing as the trainer sprites.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'music.h')
BASE = 'https://raw.githubusercontent.com/pret/pokered/master/audio/music/%s.asm'
NOTES_URL = 'https://raw.githubusercontent.com/pret/pokered/master/audio/notes.asm'

# (file, prefix in music.h, symbol, stop after this many units of length * speed or 0)
# A tune with a stop plays once; the others loop.
# Three channels: Ch1/Ch2 are the pulse voices, melody and counter-melody, and Ch3
# is the bass. Without the bass the battle themes fall silent for up to 1.2 s at
# a time. Ch4, percussion, is not reproduced.
TUNES = [
    ('gymleaderbattle', 'GYM',  'Music_GymLeaderBattle', 0),
    ('trainerbattle',   'TRN',  'Music_TrainerBattle', 0),
    ('wildbattle',      'WILD', 'Music_WildBattle', 0),
    # The victory fanfare. Without it a win played another BATTLE theme, which
    # sounded like the fight had restarted rather than ended.
    # Only the fanfare and the first phrase after it, which ends on the key note:
    # the whole piece is meant to loop under a page of text.
    ('defeatedgymleader', 'WIN', 'Music_DefeatedGymLeader', 64 * 12),
]

NOTE_NAMES = ['C_', 'C#', 'D_', 'D#', 'E_', 'F_', 'F#', 'G_', 'G#', 'A_', 'A#', 'B_']

FRAME_HZ = 4194304 / 70224.0      # the Game Boy's screen, 59.73 Hz
MAX_EVENTS = 2000     # per channel; a battle theme truncated mid-phrase loops badly


def fetch(url):
    r = subprocess.run(['curl', '-fsSL', url], capture_output=True)
    if r.returncode != 0:
        raise SystemExit('fetch failed: ' + url)
    return r.stdout.decode('utf-8', 'replace')


def note_table():
    """The twelve base periods from audio/notes.asm."""
    txt = fetch(NOTES_URL)
    vals = [int(m, 16) for m in re.findall(r'dw \$([0-9A-Fa-f]{4})', txt)][:12]
    if len(vals) != 12:
        raise SystemExit('could not read the note table')
    return [65536 - v for v in vals]      # period at octave 1


def gb_freq(periods, name, octave):
    if name not in NOTE_NAMES:
        return 0
    p = periods[NOTE_NAMES.index(name)] >> max(0, octave - 1)
    if p < 1:
        p = 1
    f = 2048 - p
    return f if 0 <= f < 2048 else 0


def tempo_of(text):
    """The song's tempo. One that changed midway would need more than this."""
    vals = set(re.findall(r'^\s*tempo (\d+)', text, re.M))
    if len(vals) != 1:
        raise SystemExit('expected one tempo, found %s' % sorted(vals))
    return int(vals.pop())


def unroll(lines):
    """Writes out the counted loops: `sound_loop 2, .x` plays from .x twice."""
    out, labels = [], {}
    for line in lines:
        line = line.split(';')[0].strip()
        m = re.match(r'(\.\w+):?$', line)
        if m:
            labels[m.group(1)] = len(out)
        m = re.match(r'sound_loop (\d+), (\.\w+)$', line)
        if m and int(m.group(1)):
            out += out[labels[m.group(2)]:] * (int(m.group(1)) - 1)
        elif line:
            out.append(line)
    return out


def parse_channel(text, symbol, periods, tempo, stop):
    """One channel -> ([(freq, duty, vol, envDir, envPeriod, ms)], loop index).

    A loop index equal to the number of events means the tune plays once."""
    body = text.split(symbol + '::', 1)
    if len(body) < 2:
        body = text.split(symbol + ':', 1)
        if len(body) < 2:
            return []
    body = body[1]
    # stop at the next channel label
    m = re.search(r'\n\w+_Ch\d+:', body)
    if m:
        body = body[:m.start()]

    octave, duty, speed, vol, env = 4, 2, 8, 15, 0
    out = []
    units, loop = 0, None

    def at(u):
        return round(u * tempo / 256.0 / FRAME_HZ * 1000)

    is_wave = symbol.endswith('_Ch3')
    for line in unroll(body.splitlines()):
        if stop and units >= stop:
            break
        if line.startswith('.mainloop'):
            loop = len(out)
        elif line.startswith('sound_loop'):
            if line.split(None, 1)[1] != '0, .mainloop':
                raise SystemExit('unsupported loop: ' + line)
        elif line.startswith('sound_call'):
            raise SystemExit('sound_call is not supported')
        elif line.startswith('octave'):
            octave = int(line.split()[1])
        elif line.startswith('duty_cycle_pattern'):
            duty = int(line.split()[1].rstrip(',')) & 3
        elif line.startswith('duty_cycle'):
            duty = int(line.split()[1]) & 3
        elif line.startswith('note_type'):
            p = [int(x) for x in re.findall(r'-?\d+', line)]
            if len(p) >= 1: speed = p[0]
            if len(p) >= 2: vol = p[1]
            if len(p) >= 3: env = p[2]
        elif line.startswith('rest'):
            n = int(re.findall(r'\d+', line)[0])
            out.append((0, duty, 0, 0, 0, at(units + n * speed) - at(units)))
            units += n * speed
        elif line.startswith('note '):
            parts = line[5:].split(',')
            nm = parts[0].strip()
            ln = int(parts[1]) if len(parts) > 1 else 1
            f = gb_freq(periods, nm, octave)
            # positive fades out, negative fades IN, over abs(env) steps
            d, per = (1, -env) if env < 0 else (-1, env)
            if per == 0:
                d = 0
            if is_wave:      # the third number is the instrument, not an envelope
                duty, d, per = env, 0, 0
            out.append((f, duty, vol, d, per, at(units + ln * speed) - at(units)))
            units += ln * speed
        if len(out) >= MAX_EVENTS:
            raise SystemExit('%s is too long' % symbol)
    if stop:
        if units != stop:
            raise SystemExit('%s has no note boundary at %d' % (symbol, stop))
        loop = len(out)
    elif loop is None:
        raise SystemExit('%s has no .mainloop' % symbol)
    return out, loop


def main():
    periods = note_table()
    sys.stderr.write('middle C check: octave 3 C_ -> %d Hz\n'
                     % (131072 // (2048 - gb_freq(periods, 'C_', 3))))
    lines = ['// GENERATED by tools/gen_music.py from pret/pokered - do not edit',
             '#pragma once', '#include <stdint.h>', '',
             '// Real Game Boy battle themes, as note events for gbsynth.cpp.',
             '// Nintendo / Game Freak / Creatures -- see CREDITS.md.',
             '',
             'struct MusicNote {',
             '  uint16_t freq;   // Game Boy frequency register, 0 = rest',
             '  uint8_t duty;',
             '  uint8_t vol;',
             '  int8_t envDir;',
             '  uint8_t envPeriod;',
             '  uint16_t ms;',
             '};', '']
    index = []
    for fn, pre, sym, stop in TUNES:
        txt = fetch(BASE % fn)
        tempo = tempo_of(txt)
        counts, loops, lengths = [], [], []
        for ch in (1, 2, 3):
            ev, loop = parse_channel(txt, '%s_Ch%d' % (sym, ch), periods, tempo, stop)
            counts.append(len(ev))
            loops.append(loop)
            lengths.append((sum(e[5] for e in ev[:loop]), sum(e[5] for e in ev[loop:])))
            name = 'MUSIC_%s_CH%d' % (pre, ch)
            lines.append('static const MusicNote %s[%d] = {' % (name, len(ev)))
            for f, d, v, ed, ep, ms in ev:
                lines.append('  { %d, %d, %d, %d, %d, %d },' % (f, d, v, ed, ep, ms))
            lines.append('};')
            lines.append('')
            sys.stderr.write('%-18s Ch%d: %3d events, %.1f s + %.1f s loop\n'
                             % ((fn, ch, len(ev)) + tuple(x / 1000.0 for x in lengths[-1])))
        if len(set(lengths)) != 1:
            raise SystemExit('%s: the channels would drift apart %s' % (fn, lengths))
        index.append((pre, fn, counts, loops))
    lines.append('struct MusicTrack {')
    lines.append('  const MusicNote *notes[3];   // pulse 1, pulse 2, wave')
    lines.append('  uint16_t count[3];')
    lines.append('  uint16_t loop[3];            // where to go back to; the end = play once')
    lines.append('  const char *name;')
    lines.append('};')
    lines.append('#define MUSIC_TRACKS %d' % len(index))
    lines.append('static const MusicTrack MUSIC_TBL[MUSIC_TRACKS] = {')
    for pre, fn, counts, loops in index:
        lines.append('  { { MUSIC_%s_CH1, MUSIC_%s_CH2, MUSIC_%s_CH3 }, {%d, %d, %d}, {%d, %d, %d}, "%s" },'
                     % ((pre,) * 3 + tuple(counts) + tuple(loops) + (fn,)))
    lines.append('};')
    lines.append('')
    open(OUT, 'w').write('\n'.join(lines))
    sys.stderr.write('wrote %s\n' % os.path.normpath(OUT))


if __name__ == '__main__':
    main()
