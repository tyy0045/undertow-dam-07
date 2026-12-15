"""Synthesize the damaged inspection glass and dam chronometer sounds.

Run from the project folder with python Tools/EntropyAudio.py. The return
sounds use the same envelopes, reflections and pitches, in reverse order.
"""

from array import array
import wave

from synthesize import DEST, Track, pitch


def directions(track, backward, level):
    track.write(level)
    # Reverse after mastering so the attack/release tails are identical too.
    with wave.open(str(DEST / (track.name + ".wav")), "rb") as src:
        frames = array("h", src.readframes(src.getnframes()))
        frames.reverse()
        with wave.open(str(DEST / (backward + ".wav")), "wb") as dst:
            dst.setparams(src.getparams())
            dst.writeframes(frames.tobytes())


def inspection_glass():
    crack = Track("inspection_break", 1.64)
    # Two stressed latches release in quick succession.
    for ts in (.058, .112):
        crack.band(ts, .135, 1580, 1750, .69, .001, 5)
        crack.tone(ts, .51, 235, .68, .001, 6, to=80, bend=1.04, fm=2.7)
    # Short resonances radiate outwards from the gasket.
    for i in range(15):
        ts = .073 + .016 * i
        freq = crack.rng.uniform(1320, 3750)
        crack.tone(ts, .47, freq, .16, .002, 3.7, bend=.5, fm=2.7)
        crack.tone(ts, .41, freq * 1.337, .083, .001, 4)
        crack.band(ts, .082, freq, 930, .2, .001, 4.6)
    # Water pressure, then the separate cascade of fragments on the floor.
    crack.band(.077, 1.432, 630, 540, .26, .24, 2)
    crack.band(.117, 1.456, 3460, 2480, .12, .36, 2.6)
    for i in range(36):
        t = .82 + .51 * (i / 36) ** 1.5
        freq = crack.rng.uniform(1100, 5800)
        crack.tone(t, .28, freq, .16, .001, 4.8, bend=.12, fm=3.74)
        crack.band(t, .065, freq, 2200, .18, .0009, 5.5)
    crack.echo(.098, .22)
    directions(crack, "inspection_reseal", .089)


def chronometer():
    clock = Track("clock_fall", .92)
    # Two teeth, a longer anchor and a low descending minor seventh.
    for t, note in ((.056, 83), (.139, 76), (.33, 73)):
        clock.tone(t, .56, pitch(note), .21, .003, 4.7, bend=.24, fm=2.12)
        clock.tone(t, .35, pitch(note - 24), .35, .004, 3.8)
        clock.band(t, .063, 2780, 1280, .3, .0005, 5)
        clock.band(t, .089, 590, 334, .28, .001, 4.7)
    clock.echo(.112, .18)
    directions(clock, "clock_rise", .099)


if __name__ == "__main__":
    DEST.mkdir(parents=True, exist_ok=True)
    inspection_glass()
    chronometer()
