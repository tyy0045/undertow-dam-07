"""Original two-part traversal score and soft metal boot foley."""
from synthesize import Track, pitch

boot = Track("step", .25)
boot.tone(.012, .2, 145, .53, .002, 5, to=55)
boot.band(.014, .105, 455, 371, .3, .001)
boot.band(.033, .18, 4390, 3240, .13, .002, 5)
boot.write(.112)

for archive in (False, True):
    t = Track("palindrome" if archive else "accelerator", 32, loop=True)
    for bar, root in enumerate((38, 38, 34, 41, 38, 38, 36, 33)):
        at = bar * 4
        if archive:
            for n in (0, 7, 14, 19):
                t.tone(at, 6, pitch(root+n), .22, .98, 1.3, bend=.26, fm=2.01, reverse=n==14)
            for i, note in enumerate((69, 72, 76, 81, 76, 72, 69)):
                t.tone(at+i*.5, 1.15, pitch(note-12*(bar%2)), .2, .01, 3, bend=1.4, fm=3.91, reverse=i>=4)
            t.band(at+.08, 3.78, 1180, 880, .059, .98, 1.2, reverse=bool(bar%2))
        else:
            for k in range(16):
                accent = k%8 in (0, 3, 6)
                t.tone(at+k*.25, .35, pitch(root+(0 if accent else 12)), .8 if accent else .25, .005, 3.6, bend=1.18,fm=2.01)
                if accent:
                    t.tone(at+k*.25, .27, 120, .85, .002, 3.5, to=47)
                if k%4 == 2:
                    t.band(at+k*.25, .22, 1600, 890, .15, .002, 4)
            for k in (0, 1, 3, 5, 6):
                t.tone(at+k*.5, 1.4, pitch(root+19+(k%3)*5), .17, .022, 3, bend=.73, fm=4)
            t.band(at+2, 2, 530, 360, .17, .043, 3, reverse=True)
    t.echo(.375,.27)
    t.write(.116)
