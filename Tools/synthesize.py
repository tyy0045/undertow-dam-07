"""Render the original Undertow music loops and UI / world effects.

Run with Python 3.9+ from any directory. No audio libraries or samples needed.
The loader expects mono little-endian PCM (16-bit at 32 kHz).
"""

from array import array
from math import cos, exp, pi, sin, sqrt, tanh
from pathlib import Path
import random
import sys
import wave


DEST = Path(__file__).resolve().parents[1] / "Content" / "Undertow" / "Audio"
RATE = 32000
STEP = 2 * pi / RATE


def pitch(note):
    return 440 * 2 ** ((note - 69) / 12)


def rms(samples):
    return sqrt(sum(v * v for v in samples) / len(samples))


class Track:
    def __init__(self, name, duration, loop=False):
        self.name = name
        self.loop = loop
        self.rng = random.Random(name)
        self.data = array("f", [0]) * round(RATE * duration)

    def layer(self, start, signal, amp, attack, decay, reverse):
        # A note crossing a loop point keeps its full tail on the next cycle.
        data = self.data
        total = len(data)
        n = len(signal)
        offset = round(start * RATE)
        ramp = max(attack * RATE, 3)
        tail = max(0.16 * n, 2)
        for i, sample in enumerate(signal):
            j = offset + (n - 1 - i if reverse else i)
            if not self.loop and not 0 <= j < total:
                continue
            a = min(1, i / ramp, (n - 1 - i) / tail)
            data[j % total] += sample * amp * a * exp(-decay * i / n)

    def tone(self, at, length, hz, amp, attack=.004, decay=4,
             to=None, bend=0., fm=0., reverse=False):
        # Exponential pitch dive (or rise) plus gently fading FM sidebands.
        n = round(length * RATE)
        omega = STEP * (hz if to is None else to)
        delta = STEP * (0 if to is None else hz - to)
        relax = exp(-6 / n)
        phase = 0
        samples = array("f")
        for i in range(n):
            phase += omega + delta
            delta *= relax
            samples.append(sin(phase + bend * sin(phase * fm)) if bend else sin(phase))
            bend *= relax
        self.layer(at, samples, amp, attack, decay, reverse)

    def band(self, at, length, hz, width, amp, attack=.006, decay=4, reverse=False):
        # Two leaky complex poles driven by noise. Their bandwidth controls
        # timbre, from pitched metal resonance through loose splashing water.
        r = exp(-pi * width / RATE)
        a, b = r * cos(hz * STEP), r * sin(hz * STEP)
        k = sqrt(6 * (1 - r * r))
        noise = self.rng.random
        samples = array("f")
        x = y = 0
        for _ in range(round(length * RATE)):
            x, y = a * x - b * y + k * (2 * noise() - 1), b * x + a * y
            samples.append(x)
        self.layer(at, samples, amp, attack, decay, reverse)

    def echo(self, delay, amount):
        data = self.data
        shift = round(RATE * delay)
        for i, v in enumerate(data[:]):
            j = i + shift
            if j < len(data) or self.loop:
                data[j % len(data)] += amount * v

    def write(self, level, ceiling=.84):
        data = self.data
        gain = level / rms(data)
        out = array("h")
        for i, sample in enumerate(data):
            fade = 1 if self.loop else min(1, i / 16, (len(data) - 1 - i) / (.045 * RATE))
            out.append(round(32767 * fade * ceiling * tanh(sample * gain / ceiling)))
        if self.loop:
            seam = abs(out[0] - out[-1])
            delta = rms([a - b for a, b in zip(out, out[1:])])
            assert seam < 5 * delta
            print(f"{self.name} seam step {seam:.0f}, RMS step {delta:.0f}")
        else:
            assert out[0] == out[-1] == 0
        print(f"{self.name:8} {len(data)/RATE:6.3f}s RMS={rms(out)/32767:.3f} "
              f"peak={max(map(abs, out))/32767:.3f}", flush=True)
        if sys.byteorder != "little":
            out.byteswap()
        path = DEST / (self.name + ".wav")
        with wave.open(str(path), "wb") as wav:
            wav.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
            wav.writeframes(out.tobytes())
        with wave.open(str(path)) as check:
            assert check.getparams()[:4] == (1, 2, RATE, len(data))
            assert path.stat().st_size == 44 + 2 * len(data)


# The river and the machine share a harmonic progression. The quiet loop
# stretches the pulse to half time. In the arena it breaks into 3 + 3 + 2.
HARMONY = [
    (33, (52, 59, 60), 76),
    (29, (53, 57, 64), 72),
    (26, (50, 57, 64), 71),
    (28, (52, 59, 65), 72),
    (33, (52, 60, 64), 76),
    (31, (52, 55, 62), 79),
    (29, (50, 57, 65), 77),
    (28, (52, 59, 63), 71),
]


def score(boss):
    m = Track("rotor" if boss else "flow", 32, True)
    for index, (bass, chord, lead) in enumerate(HARMONY):
        t = 4 * index
        root = pitch(bass)
        # Warm detuned harmonic bed with opposite-direction envelopes.
        for j, note in enumerate(chord):
            f = pitch(note)
            m.tone(t - .52, 5.4, f, .24, 1.16, .9)
            m.tone(t - .3, 5.2, f * 1.004, .16, .75, 1.15, reverse=True)
            m.tone(t, 4.2, f / 2, .17, 1.5, .8)
        m.tone(t - .15, 4.6, 2 * root, .43, .47, 1.4, bend=.65, fm=2)
        m.tone(t, 4.15, root, .52, .16, .85)
        # A signal on the far shore, anticipated by its reverse reflection.
        for offset, note, volume in [(0, lead, .24), (.75, 71, .13), (2.5, chord[1]+12, .16)]:
            when = t + offset
            f = pitch(note)
            m.tone(when - .7, .7, f, volume * .52, .014, 3, reverse=True)
            m.tone(when, 2.4, f, volume, .006, 4.9, bend=.83, fm=2.003)
            m.tone(when + .375, 1.55, f * 1.001, volume * .36, .012, 4.1)
            m.tone(when + .75, 1.5, f * 2, volume * .095, .032, 4)
        if not boss:
            for beat in (0, 2):
                m.tone(t + beat, .85, 124, .83, .008, 6, to=51)
                m.tone(t + beat + .316, .57, 95, .45, .012, 6, to=57)
                m.band(t + beat, .32, 145, 65, .12)
            for j in range(4):
                # Layer independent rolling swells so the rapids never stop.
                m.band(t+j-.3, 2.2, 230, 260, .14, .68, .8)
                m.band(t+j, 1.9, 1010, 1300, .082, .56, .8)
                m.band(t+j+.33, 2, 4830, 3950, .028, .76, .85)
                for _ in range(8):
                    m.band(t+j+m.rng.random(), m.rng.uniform(.1, .39),
                           m.rng.uniform(860, 3640), 830, .034, .042, 2)
        else:
            # Syncopated piston, with a reduced last bar before the downbeat.
            for step in range(16):
                when = t + step * .25
                if index == 7 and step >= 12:
                    break
                accent = (step % 8) in (0, 3, 6)
                f = root * (2 if accent else 4)
                m.tone(when, .29, f, .77 if accent else .31, .008, 3.2, bend=1.24, fm=2)
                m.band(when, .085, 5100, 2160, .053 if accent else .022, .001)
                if accent:
                    m.tone(when, .57, 166, 1.54, .0025, 5, to=47)
                    m.band(when, .135, 176, 136, .38, .002)
                    m.tone(when, .28, 206, .24, .0015, 6, to=85, bend=1.8, fm=1.45)
                if step % 8 == 4:
                    m.band(when, .47, 1620, 2300, .24, .002, 5.4)
                    m.tone(when, .32, 302, .41, .003, 5.3, to=158)
                    m.band(when+.035, .6, 417, 17, .067, .002, 3)
                if index > 3 and step % 2:
                    m.band(when + .125, .12, 6750, 2300, .036, .002)
            m.band(t+2, 2, 620, 510, .095, .084, 3, reverse=True)
            m.band(t+3.25, .75, 3520, 2130, .065, .045, 4, reverse=True)
            if index % 2 == 0:
                m.tone(t, 3, root*2, .43, .19, 2.1, bend=2.9, fm=1)
                m.band(t, 2.5, 5100, 3300, .052, .035, 3.25)
    m.write(.126 if boss else .109)


def effects():
    m = Track("invert", 1.55)
    for rev, t in [(True, .0), (False, .61)]:
        m.band(t, .61, 830, 810, .32, .025, 3, rev)
        m.band(t, .61, 4740, 3100, .15, .012, 4, rev)
        m.tone(t, .61, 1140, .28, .018, 3.5, to=165, reverse=rev)
        m.tone(t, .61, 350, .5, .03, 2.8, to=48, reverse=rev)
    m.tone(.584, .94, 153, 1.1, .004, 4.2, to=47)
    m.tone(.618, .86, 880, .19, .014, 3.7)
    m.echo(.133, .24)
    m.write(.166)

    m = Track("cast", .47)
    m.band(.012, .32, 1470, 1260, .31, .042, 3)
    m.band(0, .28, 380, 320, .69, .028, 3)
    m.tone(0, .34, 610, .3, .035, 2.8, to=173)
    m.tone(.014, .21, 2051, .14, .002, 4.5)
    m.write(.108)

    m = Track("frost", 1.82)
    m.band(0, 1.12, 2800, 2600, .24, .057, 4.2)
    m.tone(0, .78, 205, .86, .005, 4.2, to=64)
    for i in range(24):
        t = (i / 24) ** 1.6 * .88
        m.band(t, .067, m.rng.uniform(1200, 6900), 1300, .33, .0015)
        f = pitch(m.rng.choice([76, 81, 83, 88, 93, 95, 100]))
        m.tone(t, m.rng.uniform(.25, .9), f, .12, .002, 4.4, bend=.24, fm=2.71)
    m.echo(.108, .23)
    m.write(.123)

    m = Track("steam", 1.1)
    m.band(0, .91, 350, 270, .36, .023)
    m.band(.018, 1.04, 4480, 3030, .31, .048)
    for _ in range(20):
        m.band(m.rng.uniform(.01, .56), .042, m.rng.uniform(600, 4510), 980, .13, .001)
    m.write(.105)

    m = Track("hit", .62)
    m.tone(0, .46, 217, .93, .003, 4.2, to=48, bend=2.4, fm=1.4)
    m.band(.009, .51, 254, 152, .37)
    m.band(0, .13, 2680, 2330, .29, .001)
    m.tone(.04, .57, 562, .18, .002, 4, to=183)
    m.write(.189)

    m = Track("pulse", .219)
    m.tone(0, .18, 1160, .39, .002, 5, to=243, bend=.56, fm=1.8)
    m.tone(0, .207, 295, .81, .002, 4.2, to=91)
    m.band(0, .087, 2590, 1710, .16, .002)
    m.write(.124)

    m = Track("gate", 1.44)
    for j, note in enumerate((57, 64, 71, 76)):
        m.tone(.105*j, 1.09, pitch(note), .38, .009, 3.7, bend=.92, fm=2)
    m.band(0, .32, 320, 280, .2)
    m.echo(.205, .28)
    m.write(.119)

    m = Track("slam", 1.49)
    m.tone(0, 1.35, 151, .93, .003, 3.9, to=41, bend=1.3, fm=2)
    m.band(0, 1.25, 132, 92, .52)
    m.band(.01, .85, 1950, 2100, .19)
    m.band(.065, 1.26, 450, 350, .21, .095, 3.8)
    m.echo(.177, .25)
    m.write(.163)

    m = Track("block", .81)
    for f, amp in ((330, .41), (660, .32), (971, .16), (1507, .15), (3130, .065)):
        m.tone(0, .72, f, amp, .0025, 5.2)
    m.band(.005, .32, 780, 500, .27, .002)
    m.tone(0, .48, 121, .85, .003, 4, to=66)
    m.echo(.076, .22)
    m.write(.151)

    m = Track("end", 5.35)
    m.band(0, .69, 1240, 830, .16, .026, 3, True)
    m.band(.69, 3.16, 3890, 2700, .058, .005, 4)
    m.tone(.67, 2.66, 116, .84, .006, 5.6, to=51)
    for i, note in enumerate([33, 45, 52, 57, 61, 64, 71, 76, 81]):
        f = pitch(note)
        m.tone(.69 + .135*i, 4.1 - .11*i, f, .42, .016, 3.2, bend=.44, fm=2.01)
        m.tone(.58 + .135*i, 4.21 - .11*i, f*1.003, .32, .5, 2.4)
    m.echo(.375, .25)
    m.write(.13)


if __name__ == "__main__":
    DEST.mkdir(parents=True, exist_ok=True)
    effects()
    score(False)
    score(True)
