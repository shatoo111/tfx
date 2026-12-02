#!/usr/bin/env python3
# Writes assets/meimei-dance.wav: MeiMei's sly 8-bit dance tune, 4.8 s, timed to the dance in
# MeiMeiEffect (a beat every 0.3 s; on the odd beats MeiMei throws its head back and sings; the
# bow takes the last 0.8 s). Original, made here. Run it again after changing the notes:
#     python3 packaging/sounds/meimei-dance.py
import math, os, random, struct, wave

RATE, BEAT, LENGTH = 44100, 0.3, 4.8
EIGHTH = BEAT / 2
out = [0.0] * int(RATE * LENGTH)
NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']

def freq(name):
    note, octave = name[:-1], int(name[-1])
    return 440.0 * 2 ** ((NAMES.index(note) + 12 * (octave + 1) - 69) / 12)

def tone(start, length, name, kind, level, duty=0.5, glide=0.0, vibrato=0.0, release=0.02):
    """One note. glide: semitones to slide by over the note; vibrato: depth in semitones."""
    f0 = freq(name)
    first, count = int(start * RATE), int(length * RATE)
    phase = 0.0
    for i in range(count):
        t = i / RATE
        semis = glide * (t / length) + vibrato * math.sin(t * 2 * math.pi * 7) * min(1.0, t / 0.15)
        phase = (phase + f0 * 2 ** (semis / 12) / RATE) % 1.0
        if kind == 'square':
            v = 1.0 if phase < duty else -1.0
        elif kind == 'triangle':
            v = 4 * abs(phase - 0.5) - 1
        else:
            v = math.sin(phase * 2 * math.pi)
        envelope = min(1.0, t / 0.003) * min(1.0, (length - t) / release)
        k = first + i
        if k < len(out):
            out[k] += v * level * envelope

def kick(start, level=0.55):
    phase = 0.0
    for i in range(int(0.09 * RATE)):
        t = i / RATE
        phase += (55 + 110 * math.exp(-t * 40)) / RATE
        k = int(start * RATE) + i
        if k < len(out):
            out[k] += math.sin(phase * 2 * math.pi) * level * math.exp(-t * 30)

def tick(start, level=0.08):
    rnd = random.Random(int(start * 1000))
    for i in range(int(0.025 * RATE)):
        k = int(start * RATE) + i
        if k < len(out):
            out[k] += (rnd.random() * 2 - 1) * level * math.exp(-i / (0.005 * RATE))

# The sneaky walk: a staccato bass creeping up chromatically, in eighths, until the ending.
bass = (['E2', None, 'E2', 'G2', 'A2', None, 'A#2', 'B2'] * 3)[:22]
for i, note in enumerate(bass):
    if note:
        tone(i * EIGHTH, EIGHTH * 0.55, note, 'triangle', 0.42, release=0.01)
for b in range(0, 12, 2):
    kick(b * BEAT)
for b in range(11):
    tick(b * BEAT + EIGHTH)

# The tune in eighths (None is a rest): the sly hook, a cheeky climb, a creeping slide down.
lead = ['E5', None, 'G5', None, 'F#5', 'E5', None, 'B4',
        'E5', None, 'G5', None, 'A5', 'A#5', 'B5', None,
        'G5', 'F#5', 'F5', 'E5', 'D#5', None]
for i, note in enumerate(lead):
    if note:
        tone(i * EIGHTH, EIGHTH * 0.6, note, 'square', 0.15, duty=0.25, release=0.015)

# A little "wheee" upward on the beats where MeiMei throws its head back and sings.
for b in (1, 5, 9):
    tone(b * BEAT + 0.02, 0.12, 'B5', 'sine', 0.12, glide=7, release=0.03)

# The bow: "shave and a haircut — two bits", the last two notes landing as MeiMei bows.
ending = [(3.40, 0.19, 'E5'), (3.60, 0.09, 'B4'), (3.70, 0.09, 'B4'), (3.80, 0.19, 'C5'),
          (4.00, 0.19, 'B4'), (4.40, 0.16, 'D#5'), (4.58, 0.20, 'E5')]
for start, length, note in ending:
    tone(start, length, note, 'square', 0.17, duty=0.25, release=0.03)
for start, note in [(3.40, 'E3'), (3.80, 'A2'), (4.00, 'B2'), (4.40, 'B2'), (4.58, 'E2')]:
    tone(start, 0.16, note, 'triangle', 0.40, release=0.02)
kick(4.58, 0.6)
# A shiny chord under the last note, with a wobble.
for note in ['G#5', 'B5', 'E6']:
    tone(4.58, 0.21, note, 'square', 0.06, duty=0.125, vibrato=0.25, release=0.06)

peak = max(abs(v) for v in out)
scale = 0.8 / peak if peak > 0 else 1.0
path = os.path.join(os.path.dirname(__file__), '..', '..', 'assets', 'meimei-dance.wav')
with wave.open(path, 'wb') as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(RATE)
    w.writeframes(b''.join(struct.pack('<h', int(max(-1.0, min(1.0, v * scale)) * 32767)) for v in out))
print('wrote', os.path.normpath(path))
