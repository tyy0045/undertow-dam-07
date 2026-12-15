"""Prepare local channel 07 voice takes for the 32 kHz mono game mixer."""
from array import array
from pathlib import Path
from math import exp, sin, pi, tanh, sqrt
import wave
import random
import sys

root = Path(__file__).resolve().parents[1]
for path in sorted((root / 'Intermediate/Radio').glob('radio*.wav')):
    if len(sys.argv)>1 and int(path.stem[5:])<int(sys.argv[1]):
        continue
    with wave.open(str(path), 'rb') as src:
        assert (src.getframerate(), src.getsampwidth(), src.getnchannels()) == (32000, 2, 1)
        data = array('h', src.readframes(src.getnframes()))
    speech = [i for i, x in enumerate(data) if abs(x)>120]
    data = data[max(0, speech[0]-800):speech[-1]+1250]
    scale = .12/sqrt(sum(x*x for x in data)/len(data))
    voice = array('h')
    rng = random.Random(path.name)
    low = high = noise = 0.
    for j in range(-4160,len(data)+4270):
        # Mechanical squelch, followed by a 340-3900 Hz desk intercom.
        x = data[j]*scale if 0 <= j < len(data) else 0.
        low += .065*(x-low)
        high += .535*(x-low-high)
        n = j+4160
        t = n/32000
        k = max(0,1-n/3000) + max(0,1-abs(j-len(data)-900)/1700)
        noise = .48*noise+.52*rng.uniform(-1,1)
        y = .72*tanh(high*2.9) + noise*(.012+.19*k)
        y += .063*sin(2*pi*970*t)*exp(-t*20)
        if n>1430: y += .073*voice[n-1430]/32768
        voice.append(int(y*31400*min(1,n/125,(len(data)+4270-j)/180)))
    with wave.open(str(root/'Content/Undertow/Audio'/path.name),'wb') as dst:
        dst.setparams((1,2,32000,0,'NONE','NONE'))
        dst.writeframes(voice)
    print(path.name,round(len(voice)/32000,2))
