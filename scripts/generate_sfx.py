#!/usr/bin/env python3
"""Procedural 8-bit SFX & looping Chiptune BGM generator for AlchemiCore.
Uses Python stdlib only (wave, math, struct, random, os).
"""

import math
import os
import random
import struct
import wave

SAMPLE_RATE = 22050


def write_wav(path, samples):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for s in samples:
            clamped = max(-1.0, min(1.0, s))
            frames.extend(struct.pack("<h", int(clamped * 32767)))
        wf.writeframes(bytes(frames))


def square_wave(phase, duty=0.5):
    p = (phase / (2.0 * math.pi)) % 1.0
    return 1.0 if p < duty else -1.0


def tri_wave(phase):
    return (2.0 / math.pi) * math.asin(math.sin(phase))


def gen_shoot():
    dur = 0.09
    n = int(SAMPLE_RATE * dur)
    out = []
    phase = 0.0
    for i in range(n):
        p = i / n
        freq = 880.0 - 540.0 * p
        phase += 2.0 * math.pi * freq / SAMPLE_RATE
        env = (1.0 - p) ** 1.6
        out.append(square_wave(phase, 0.35) * 0.22 * env)
    return out


def gen_electro():
    dur = 0.26
    n = int(SAMPLE_RATE * dur)
    rng = random.Random(101)
    out = []
    phase = 0.0
    for i in range(n):
        p = i / n
        freq = 1200.0 + 450.0 * math.sin(p * 42.0) - 600.0 * p
        phase += 2.0 * math.pi * max(120.0, freq) / SAMPLE_RATE
        env = (1.0 - p) ** 1.2
        crackle = rng.uniform(-1.0, 1.0) * (0.45 if (i % 7 == 0) else 0.15)
        out.append((square_wave(phase) * 0.28 + crackle) * env)
    return out


def gen_combust():
    dur = 0.36
    n = int(SAMPLE_RATE * dur)
    rng = random.Random(202)
    out = []
    phase = 0.0
    lp = 0.0
    for i in range(n):
        p = i / n
        freq = 160.0 * (1.0 - 0.72 * p)
        phase += 2.0 * math.pi * max(35.0, freq) / SAMPLE_RATE
        noise = rng.uniform(-1.0, 1.0)
        lp = lp * 0.75 + noise * 0.25
        env = (1.0 - p) ** 1.4
        out.append((math.sin(phase) * 0.55 + lp * 0.65) * env)
    return out


def gen_steam():
    dur = 0.32
    n = int(SAMPLE_RATE * dur)
    rng = random.Random(303)
    out = []
    prev = 0.0
    for i in range(n):
        p = i / n
        white = rng.uniform(-1.0, 1.0)
        hp = white - 0.75 * prev
        prev = white
        attack = min(1.0, p * 12.0)
        decay = (1.0 - p) ** 1.1
        out.append(hp * 0.32 * attack * decay)
    return out


def gen_hit():
    dur = 0.18
    n = int(SAMPLE_RATE * dur)
    out = []
    phase = 0.0
    for i in range(n):
        p = i / n
        freq = 210.0 - 140.0 * p
        phase += 2.0 * math.pi * max(50.0, freq) / SAMPLE_RATE
        env = (1.0 - p) ** 1.8
        out.append(tri_wave(phase) * 0.48 * env)
    return out


def gen_wave():
    notes = [523.25, 659.25, 783.99, 1046.50]
    note_dur = 0.09
    out = []
    for freq in notes:
        n = int(SAMPLE_RATE * note_dur)
        for i in range(n):
            t = i / SAMPLE_RATE
            p = i / n
            env = min(1.0, p * 15.0) * (1.0 - p * 0.65)
            out.append(square_wave(2.0 * math.pi * freq * t, 0.4) * 0.22 * env)
    return out


def gen_coin():
    # Bright 2-note arcade coin ding (B5 -> E6)
    notes = [(987.77, 0.055), (1318.51, 0.14)]
    out = []
    for freq, dur in notes:
        n = int(SAMPLE_RATE * dur)
        for i in range(n):
            t = i / SAMPLE_RATE
            p = i / n
            env = min(1.0, p * 25.0) * ((1.0 - p) ** 1.3)
            out.append((square_wave(2.0 * math.pi * freq * t, 0.25) * 0.16 +
                        math.sin(2.0 * math.pi * freq * t) * 0.14) * env)
    return out


def gen_buy():
    # Crisp 3-note shop upgrade chime (G5 -> B5 -> D6)
    notes = [783.99, 987.77, 1174.66]
    out = []
    for idx, freq in enumerate(notes):
        dur = 0.065 if idx < 2 else 0.16
        n = int(SAMPLE_RATE * dur)
        for i in range(n):
            t = i / SAMPLE_RATE
            p = i / n
            env = min(1.0, p * 20.0) * ((1.0 - p) ** 1.2)
            out.append(tri_wave(2.0 * math.pi * freq * t) * 0.30 * env)
    return out


def gen_dash():
    # Crisp airy whoosh + rising pitch blip
    dur = 0.16
    n = int(SAMPLE_RATE * dur)
    rng = random.Random(404)
    out = []
    phase = 0.0
    prev = 0.0
    for i in range(n):
        p = i / n
        freq = 320.0 + 480.0 * p
        phase += 2.0 * math.pi * freq / SAMPLE_RATE
        white = rng.uniform(-1.0, 1.0)
        hp = white - 0.65 * prev
        prev = white
        env = min(1.0, p * 10.0) * ((1.0 - p) ** 1.4)
        out.append((hp * 0.24 + math.sin(phase) * 0.18) * env)
    return out


def gen_ult():
    # Dramatic Anime Cut-in power-up shimmer + resonant bass impact
    dur = 0.55
    n = int(SAMPLE_RATE * dur)
    rng = random.Random(505)
    out = []
    p1 = 0.0
    p2 = 0.0
    for i in range(n):
        p = i / n
        # Rising heroic chord sweep + sub impact
        f_lead = 440.0 + 660.0 * (p ** 0.7)
        f_bass = 130.0 * (1.0 - 0.45 * p)
        p1 += 2.0 * math.pi * f_lead / SAMPLE_RATE
        p2 += 2.0 * math.pi * f_bass / SAMPLE_RATE
        env = min(1.0, p * 18.0) * ((1.0 - p) ** 1.1)
        shimmer = square_wave(p1, 0.25) * 0.18 + math.sin(p1 * 1.5) * 0.16
        sub = math.sin(p2) * 0.40 * ((1.0 - p) ** 1.6)
        spark = rng.uniform(-1.0, 1.0) * 0.12 * max(0.0, 1.0 - p * 3.0)
        out.append((shimmer + sub + spark) * env)
    return out


def gen_victory():
    melody = [
        (523.25, 0.11), (659.25, 0.11), (783.99, 0.11),
        (1046.50, 0.22), (783.99, 0.11), (1046.50, 0.36)
    ]
    out = []
    for freq, dur in melody:
        n = int(SAMPLE_RATE * dur)
        for i in range(n):
            t = i / SAMPLE_RATE
            p = i / n
            env = min(1.0, p * 16.0) * ((1.0 - p) ** 0.85)
            val = square_wave(2.0 * math.pi * freq * t, 0.35) * 0.20 + tri_wave(2.0 * math.pi * freq * 0.5 * t) * 0.15
            out.append(val * env)
    return out


def gen_gameover():
    melody = [(392.00, 0.18), (349.23, 0.18), (311.13, 0.18), (261.63, 0.42)]
    out = []
    for freq, dur in melody:
        n = int(SAMPLE_RATE * dur)
        for i in range(n):
            t = i / SAMPLE_RATE
            p = i / n
            env = min(1.0, p * 12.0) * ((1.0 - p) ** 1.1)
            val = tri_wave(2.0 * math.pi * freq * t) * 0.32 + square_wave(2.0 * math.pi * freq * 0.5 * t, 0.5) * 0.10
            out.append(val * env)
    return out


def midi_to_hz(m):
    return 440.0 * (2.0 ** ((m - 69) / 12.0))


def gen_bgm_loop(boss=False):
    """Generate a seamless 8-second looping chiptune BGM (battle or boss)."""
    bpm = 148.0 if boss else 128.0
    step_dur = 60.0 / bpm / 2.0  # 8th notes
    steps = 32  # 4 bars seamless loop

    if not boss:
        # Cheerful, cute pastel adventure melody in C major (Chiikawa vibe!)
        lead = [
            72, 76, 79, 76, 84, 79, 76, 74,
            72, 74, 76, 79, 81, 79, 76, 74,
            76, 79, 84, 81, 79, 76, 74, 72,
            74, 76, 79, 74, 72, 0,  79, 0
        ]
        bass = [
            48, 0, 55, 0, 48, 0, 55, 0,
            45, 0, 52, 0, 45, 0, 52, 0,
            41, 0, 48, 0, 43, 0, 50, 0,
            43, 0, 50, 0, 48, 0, 55, 0
        ]
    else:
        # Intense heroic Boss battle theme in A minor
        lead = [
            69, 72, 76, 75, 76, 81, 79, 76,
            72, 76, 79, 76, 74, 72, 71, 69,
            69, 72, 76, 81, 84, 83, 81, 79,
            76, 74, 72, 71, 69, 71, 72, 76
        ]
        bass = [
            45, 45, 57, 45, 45, 45, 57, 45,
            41, 41, 53, 41, 43, 43, 55, 43,
            45, 45, 57, 45, 48, 48, 60, 48,
            43, 43, 55, 43, 40, 40, 52, 40
        ]

    rng = random.Random(777 if not boss else 888)
    out = []
    step_samples = int(SAMPLE_RATE * step_dur)

    for s in range(steps):
        ln = lead[s]
        bn = bass[s]
        lh = midi_to_hz(ln) if ln > 0 else 0.0
        bh = midi_to_hz(bn) if bn > 0 else 0.0
        has_hat = (s % 2 == 1)
        has_kick = (s % 4 == 0)

        for i in range(step_samples):
            t = i / SAMPLE_RATE
            p = i / step_samples
            val = 0.0

            if lh > 0.0:
                env_l = min(1.0, p * 18.0) * (1.0 - 0.55 * p)
                duty = 0.25 if not boss else 0.35
                val += square_wave(2.0 * math.pi * lh * t, duty) * 0.11 * env_l

            if bh > 0.0:
                env_b = min(1.0, p * 22.0) * (1.0 - 0.40 * p)
                val += tri_wave(2.0 * math.pi * bh * t) * 0.16 * env_b

            if has_kick and p < 0.35:
                kp = p / 0.35
                kf = 120.0 * (1.0 - 0.65 * kp)
                val += math.sin(2.0 * math.pi * kf * t) * 0.14 * (1.0 - kp)

            if has_hat and p < 0.18:
                hp = p / 0.18
                val += rng.uniform(-1.0, 1.0) * 0.04 * (1.0 - hp)

            out.append(val)
    return out


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    sfx_dir = os.path.join(root, "assets", "sfx")
    os.makedirs(sfx_dir, exist_ok=True)
    os.makedirs(os.path.join(root, "assets", "fonts"), exist_ok=True)

    clips = {
        "shoot.wav":      gen_shoot(),
        "electro.wav":    gen_electro(),
        "combust.wav":    gen_combust(),
        "steam.wav":      gen_steam(),
        "hit.wav":        gen_hit(),
        "wave.wav":       gen_wave(),
        "coin.wav":       gen_coin(),
        "buy.wav":        gen_buy(),
        "dash.wav":       gen_dash(),
        "ult.wav":        gen_ult(),
        "victory.wav":    gen_victory(),
        "gameover.wav":   gen_gameover(),
        "bgm_battle.wav": gen_bgm_loop(boss=False),
        "bgm_boss.wav":   gen_bgm_loop(boss=True),
    }

    for filename, samples in clips.items():
        out_path = os.path.join(sfx_dir, filename)
        write_wav(out_path, samples)
        print(f"Generated {filename} ({len(samples)} samples)")


if __name__ == "__main__":
    main()
