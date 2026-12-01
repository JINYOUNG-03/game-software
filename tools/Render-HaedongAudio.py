"""Render the original Haedong soundtrack and game sounds using only Python's standard library."""

from array import array
from math import cos, exp, pi, sin, sqrt, tau, tanh
from pathlib import Path
from random import Random
import sys
import wave


RATE = 22050
OUTPUT = Path(__file__).resolve().parents[1] / "resource" / "Audio"


def frequency(note):
    return 440 * 2 ** ((note - 69) / 12)


def fade(t, duration, attack, release):
    return min(1, t / attack, (duration - t) / release)


def write_wave(name, channels, peak):
    scale = peak * 32767 / max(abs(value) for channel in channels for value in channel)
    samples = array("h", (round(scale * value) for frame in zip(*channels) for value in frame))
    if sys.byteorder == "big":
        samples.byteswap()
    with wave.open(str(OUTPUT / (name + ".wav")), "wb") as output:
        output.setparams((len(channels), 2, RATE, 0, "NONE", "not compressed"))
        output.writeframes(samples.tobytes())


def stereo(duration):
    return (array("f", [0]) * round(duration * RATE), array("f", [0]) * round(duration * RATE))


def place(track, material, at, gain, pan):
    left, right = track
    left_gain = gain * sqrt((1 - pan) / 2)
    right_gain = gain * sqrt((1 + pan) / 2)
    start = round(at * RATE)
    for i, value in enumerate(material):
        index = (start + i) % len(left)
        left[index] += value * left_gain
        right[index] += value * right_gain


def pluck(note, duration, seed):
    rng = Random(seed)
    hz = frequency(note)
    for i in range(round(duration * RATE)):
        t = i / RATE
        phase = tau * hz * (t + .0018 * (1 - exp(-23 * t)))
        body = (
            sin(phase) * exp(-2.0 * t)
            + .42 * sin(2.003 * phase) * exp(-3.1 * t)
            + .24 * sin(3.011 * phase) * exp(-5.8 * t)
            + .14 * sin(5.023 * phase) * exp(-12.0 * t)
        )
        string_noise = .13 * rng.uniform(-1, 1) * exp(-52 * t)
        yield fade(t, duration, .007, .27) * (body + string_noise)


def flute(note, duration, seed):
    rng = Random(seed)
    hz = frequency(note)
    phase = breath = 0
    for i in range(round(duration * RATE)):
        t = i / RATE
        bend = -.037 * exp(-14 * t) + .007 * fade(t, duration, .36, .16) * sin(tau * 4.6 * t)
        phase += tau * hz * (1 + bend) / RATE
        breath += .15 * (rng.uniform(-1, 1) - breath)
        envelope = fade(t, duration, .11, .26) * (1 + .11 * sin(tau * 2.7 * t))
        yield envelope * (.67 * sin(phase) + .20 * sin(2 * phase) + .06 * sin(3 * phase) + .32 * breath)


def theme():
    # Six four-bar phrases at 90 BPM, centered on D with a five-note melody.
    beat = 2 / 3
    track = stereo(96 * beat)
    phrases = (
        ((2, 62, 1.8), (5, 65, 1.0), (6.5, 67, 1.3), (10, 69, 2.1), (13, 65, 1.45)),
        ((1, 67, 1.4), (3.5, 65, 2.0), (7, 62, 2.4), (12, 60, 1.1), (14, 62, 1.3)),
        ((2, 69, 2.5), (6, 72, 1.15), (8, 74, 2.5), (12, 72, 1.1), (14, 67, 1.3)),
        ((1, 65, 1.6), (4, 67, 1.4), (6, 69, 2.8), (11, 65, 1.8), (14, 62, 1.5)),
        ((2, 62, 1.6), (5, 65, 1.2), (7, 67, 1.8), (10, 69, 1.5), (13, 72, 2.0)),
        ((1, 69, 1.6), (4, 67, 1.8), (8, 65, 1.5), (11, 62, 2.8)),
    )
    bass = (38, 38, 41, 36, 38, 43, 36, 38, 41, 43, 36, 38,
            43, 43, 38, 36, 38, 41, 36, 43, 41, 36, 43, 38)
    for section, phrase in enumerate(phrases):
        for at, note, length in phrase:
            start = (section * 16 + at) * beat
            voice = tuple(flute(note, length * beat, 500 + section * 16 + int(at)))
            place(track, voice, start, .30, .15)
            place(track, voice, start + .18, .065, -.54)
            place(track, voice, start + .37, .026, .46)
    for bar, root in enumerate(bass):
        start = bar * 4 * beat
        pattern = ((0, root, .36), (1.5, root + 12, .18), (2.5, root + 19, .15))
        if bar % 4 in (1, 2):
            pattern += ((3.5, root + 12, .11),)
        for at, note, gain in pattern:
            voice = tuple(pluck(note, 1.8, 191 + bar * 7 + note))
            place(track, voice, start + at * beat, gain, -.24)
            place(track, voice, start + at * beat + .24, gain * .19, .51)
        if bar % 4 in (0, 2):
            drum = (
                fade(i / RATE, .38, .007, .12) * exp(-i / (RATE * .085)) *
                sin(tau * (68 * i / RATE + 1.12 * (1 - exp(-15 * i / RATE))))
                for i in range(round(.38 * RATE))
            )
            place(track, drum, start + 3 * beat, .12, .04)
    write_wave("muyeon_theme", track, .58)


def ambience(harbor):
    duration = 16
    overlap = 2
    rng = Random(3702 if harbor else 8951)
    channels = stereo(duration + overlap)
    sky = foam = left_air = right_air = 0
    for i in range(len(channels[0])):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        sky += .008 * (noise - sky)
        foam += .10 * (noise - foam)
        left_air += .049 * (rng.uniform(-1, 1) - left_air)
        right_air += .049 * (rng.uniform(-1, 1) - right_air)
        if harbor:
            swell = (.5 + .5 * sin(tau * t / 4 + .6 * sin(tau * t / 8))) ** 2
            center = .47 * sky + (.12 + .54 * swell) * foam
            width = .17 + .28 * swell
        else:
            gust = .38 + .25 * sin(tau * t / 8) + .24 * sin(tau * t / 5.4 + .6)
            center = (.2 + gust) * (.73 * sky + .09 * foam)
            width = .12 + .21 * gust
        channels[0][i] = center + width * left_air
        channels[1][i] = center + width * right_air

    loop = stereo(duration)
    for source, target in zip(channels, loop):
        target[:] = source[:len(target)]
        for i in range(overlap * RATE):
            mix = .5 - .5 * cos(pi * i / (overlap * RATE - 1))
            target[i] = source[len(target) + i] * (1 - mix) + target[i] * mix

    if harbor:
        for at, pan in ((3.6, -.55), (9.6, .48), (13.8, -.34)):
            creak = []
            grain = 0
            for i in range(round(.84 * RATE)):
                t = i / RATE
                grain += .11 * (rng.uniform(-1, 1) - grain)
                phase = tau * (118 * t + 24 * t * t + .62 * sin(tau * 1.8 * t))
                creak.append(fade(t, .84, .16, .33) *
                             (.32 * sin(phase) + .27 * sin(2.11 * phase) + grain) *
                             (.68 + .32 * sin(tau * 14 * t)))
            place(loop, creak, at, .055, pan)
    else:
        for at, pan in ((2.7, -.56), (2.95, -.53), (9.5, .51), (9.83, .45), (13.1, -.18)):
            chirp = (
                fade(i / RATE, .18, .035, .062) *
                sin(tau * (1320 * i / RATE + 4800 * (i / RATE)**2 - 18080 * (i / RATE)**3))
                for i in range(round(.18 * RATE))
            )
            place(loop, chirp, at, .044, pan)
    write_wave("harbor" if harbor else "countryside", loop, .40 if harbor else .34)


def transient(name, duration, peak, render):
    rng = Random(5267)
    slow = medium = 0
    samples = []
    for i in range(round(duration * RATE)):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        slow += .027 * (noise - slow)
        medium += .22 * (noise - medium)
        value = render(t, noise, slow, medium)
        samples.append(tanh(value) * fade(t, duration, .0025, .035))
    write_wave(name, (samples,), peak)


def effects():
    def pulse(t, hz, decay):
        return sin(tau * hz * t) * exp(-decay * t)

    transient("step_road", .19, .28, lambda t, n, low, mid:
              .47 * pulse(t, 118, 32) + exp(-22 * t) * (2.5 * low + 1.05 * mid + .16 * n))
    transient("step_grass", .22, .25, lambda t, n, low, mid:
              .26 * pulse(t, 100, 31) + exp(-16 * t) * (2 * low + .68 * n - .39 * mid))
    transient("swing", .28, .42, lambda t, n, low, mid:
              sin(pi * t / .28)**3 * (3.1 * mid + .62 * n + 1.5 * low)
              + .13 * pulse(t, 890, 30))
    transient("hit", .26, .61, lambda t, n, low, mid:
              pulse(t, 107, 16) + exp(-28 * t) * (4 * low + 1.5 * mid + .52 * n)
              + .27 * pulse(t, 1403, 21) + .13 * pulse(t, 2261, 20))
    transient("hurt", .30, .58, lambda t, n, low, mid:
              sin(tau * (78 * t + .95 * (1 - exp(-30 * t)))) * exp(-15 * t)
              + exp(-30 * t) * (4.4 * low + .8 * mid + .21 * n))
    transient("dodge", .28, .40, lambda t, n, low, mid:
              sin(pi * t / .28)**2 * (3 * low + 1.35 * mid + .68 * n)
              + .32 * pulse(t, 75, 19))
    transient("loot", .32, .41, lambda t, n, low, mid:
              pulse(t, 1384, 18) + .49 * pulse(t, 2194, 23) +
              (.48 * pulse(t - .068, 1825, 16) if t >= .068 else 0) + exp(-30 * t) * .4 * mid)
    transient("potion", .39, .38, lambda t, n, low, mid:
              .48 * pulse(t, 620, 14) + .24 * pulse(t, 943, 16)
              + sin(tau * (107 * t + 171 * t * t) + 1.3 * sin(tau * 13 * t)) *
              (.65 * sin(pi * t / .39)**2) + 1.1 * exp(-12 * t) * low)
    transient("trade", .38, .43, lambda t, n, low, mid:
              .63 * pulse(t, 1518, 17) + .33 * pulse(t, 2790, 24) + exp(-35 * t) * .61 * mid
              + (pulse(t - .08, 1210, 16) + .43 * pulse(t - .08, 2310, 21) if t >= .08 else 0))

    write_wave("dialogue", (tuple(pluck(65, .48, 110)),), .27)


if __name__ == "__main__":
    OUTPUT.mkdir(parents=True, exist_ok=True)
    theme()
    ambience(True)
    ambience(False)
    effects()
