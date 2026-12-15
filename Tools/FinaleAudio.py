"""Synthesize the Warden's score, incoming strike, fanfare and collapse.
Run python Tools/FinaleAudio.py. Shares the 32 kHz PCM writer with the game.
"""

from synthesize import Track, pitch


def entry():
    siren = Track("wake", 4.9)
    for i in range(3):
        at = i * .14
        siren.band(at, 3.2, 50 + i * 83, 21, .27, .63, .9, True)
        siren.tone(at, 3.33, 160 - i * 9, .7, .19, 1.2,
                   to=(55, 82.4, 110)[i], bend=3, fm=1, reverse=True)
    siren.band(.18, 2.98, 1100, 900, .22, .04, 3, True)
    for at, vol in [(.6, .5), (1.35, .82), (2.11, 1.), (3.11, 1.36)]:
        siren.tone(at, 1.6, 130, vol, to=39, bend=2, fm=1.41)
        siren.band(at, 1.54, 210, 124, .24 * vol, .004)
        siren.band(at, 1.23, 2400, 1800, .16 * vol, .006)
    siren.echo(.236, .3)
    siren.write(.175)


def alarm():
    mark = Track("trace", 1.07)
    for i, at in enumerate((0, .29, .55, .73, .85, .94)):
        mark.tone(at, .124, 760 + i * 92, .38, .005, 3.5,
                  to=640 + i * 78, bend=.19, fm=2.1)
        mark.tone(at, .15, 220, .26, .006, 4, to=110)
    mark.band(0, 1.01, 277, 170, .2, .03, 3, True)
    mark.write(.10)


def divide():
    horn = Track("rift", 2.96)
    for i, hz in enumerate((49, 73.42, 98, 146.8, 196, 293.66, 415.3)):
        horn.tone(.036 * i, 2.6, hz * 1.44, .63 / (1 + i / 2), .012, 2,
                  to=hz, bend=2.2, fm=1.01)
        horn.band(.15 * i, 1.64, 2800 + i * 370, 2800, .09, .002)
    horn.band(0, 2.88, 86, 32, .31, .024, 2.76)
    horn.echo(.178, .31)
    horn.write(.18)


def helix():
    # A 144 BPM pattern in groups of five + three. Upper arpeggios
    # anticipate each downbeat in reverse, then answer in forward time.
    beat = 60 / 144
    music = Track("helix", 48 * beat, True)
    for j, bass in enumerate((33, 29, 38, 31, 33, 28)):
        start = j * 8 * beat
        root = pitch(bass)
        palette = (0, 7, 12, 15 if j in (0, 2, 4) else 16)
        music.tone(start - beat * .36, beat * 9, root, .77, .21, 1.2)
        for i, offset in enumerate(palette):
            hz = pitch(12 + bass + offset)
            music.tone(start, 8 * beat, hz, .29, 1., 1.5, bend=1.16, fm=1.)
            music.tone(start, 8 * beat, hz * 1.004, .18, .3, 1.2, reverse=True)
            at = start + (0, 2, 5, 7)[i] * beat
            music.tone(at, 1.1, hz * 2, .28, .02, 4, bend=.64, fm=2)
            music.tone(at - .86, .86, hz * 2, .2, .012, 3, reverse=True)
        for n in range(16):
            at = start + n * .5 * beat
            accent = n in (0, 6, 10, 13)
            music.tone(at, .28, root * (2 if accent else 4), .91 if accent else .37,
                       .006, 4, bend=1.45, fm=2)
            music.band(at, .076, 4850, 2430, .064 if n % 2 else .023, .001, 5)
            if accent:
                music.tone(at, .82, 138, 1.57, .003, 5, to=46)
                music.band(at, .36, 142, 125, .32, .001, 5)
            if n in (4, 12):
                music.band(at, .51, 1960, 2270, .22, .003, 5.4)
                music.tone(at, .4, 243, .46, to=133, bend=2., fm=1.32)
        music.band(start + beat * 4, beat * 4, 450, 307, .14, .058, 3.2, True)
    music.write(.127)


def fracture():
    crash = Track("fracture", 4.37)
    for at in (0, .34, .67, .91):
        crash.tone(at, .72, 148, .56, .005, 5, to=56)
        crash.band(at, .68, 780, 483, .18, .001, 4.1)
    crash.band(0, 1.3, 3420, 3600, .17, .008, 4, True)
    crash.band(1.3, 2.7, 62, 26, .42, .003, 2.33)
    crash.tone(1.29, 3., 128, 1.36, .012, 3.2, to=30, bend=1.7, fm=1.1)
    crash.band(1.3, 2.44, 1345, 2106, .29, .005, 3.4)
    for i in range(34):
        at = 1.31 + crash.rng.random() ** 2 * 1.96
        f = pitch(crash.rng.choice((76, 83, 88, 93, 95)))
        crash.tone(at, 1.06, f, .098, .004, 4.54, bend=.46, fm=2.18)
    crash.echo(.181, .27)
    crash.write(.154)


if __name__ == "__main__":
    entry()
    alarm()
    divide()
    fracture()
    helix()
