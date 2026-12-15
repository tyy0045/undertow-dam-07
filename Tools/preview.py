"""Assemble the actual -UTReel 30 fps UE captures and mix local game stems."""
from pathlib import Path
from array import array
import wave,sys,subprocess,math
root=Path(__file__).resolve().parents[1]
folder=root/'Saved'/'Rushes'/'Saved'/'Cut'
music=root/'Content'/'Undertow'/'Audio'
out=root/'Dist'/'Undertow-Gameplay.mp4'
fps=30
rate=32000
shots=[]
starts={}
for take in [2,4,3,5,6,7,8,9,10,11,12,13,14,1]:
    frames=sorted(folder.glob('%02d_*.png'%take))
    assert frames,take
    # Cut before the voice line changes, preserving the normal game clock.
    starts[take]=len(shots)/fps
    print('%02d %6.2f + %.2f'%(take,starts[take],len(frames)/fps),flush=True)
    shots.extend(frames)
duration=len(shots)/fps
assert 32<duration<57,duration
n=round(duration*rate)
channels=[array('f',[0])*n,array('f',[0])*n]
def mix(source,at,volume=1.,pan=0.,limit=100.,rise=.009,tail=.08,reverse=False):
    with wave.open(str(music/(source+'.wav'))) as sound:
        assert sound.getnchannels()==1 and sound.getframerate()==rate
        samples=array('h',sound.readframes(sound.getnframes()))
    if reverse: samples.reverse()
    pos=int(at*rate)
    count=min(n-pos,len(samples),int(limit*rate))
    a,b=channels
    lv=volume*math.sqrt(1.-pan)
    rv=volume*math.sqrt(1.+pan)
    fadein=1./(rate*rise)
    fadeout=1./(rate*tail)
    for j in range(max(-pos,0),count):
        y=samples[j]*min(1.,j*fadein,(count-j)*fadeout)
        a[j+pos]+=y*lv
        b[j+pos]+=y*rv
s=starts
mix('palindrome',0,.52,limit=s[8]+.93,rise=.47,tail=1.6)
mix('radio00',.13,.92,limit=s[3]-.2,tail=.16)
mix('cast',s[4],.53,-.1)
mix('inspection_reseal',s[4]+.52,.54,.3)
mix('fracture',s[3]+.67,.61,-.07)
mix('slam',s[3]+1.48,.44,.15)
mix('radio05',s[5]-.19,.91)
mix('invert',s[5]+.49,.44,.1)
for j in range(4):
    mix('frost',s[5]+.89+j*.79,.33,(-1)**j*.4)
for j in range(6):
    mix('step',s[6]+.22+j*.51,.49,.16*(-1)**j)
mix('radio07',s[7]-.85,.91)
mix('gate',s[7]+.11,.33,.31)
mix('gate',s[7]+3.23,.39,-.31)
mix('rotor',s[7],.51,limit=s[10]-s[7]+1,rise=1.4,tail=1.35)
mix('radio12',s[8]+.13,.89)
mix('block',s[8]+.74,.59,.25)
mix('block',s[9]-.33,.55,-.31)
mix('wake',s[9],.63)
mix('helix',s[9]+2,.61,limit=s[14]-s[9]-1,rise=.55,tail=1.3)
mix('radio15',s[10]+.22,.91)
for j in range(9):
    mix('pulse',s[10]+.68+j*.257,.29,.19)
mix('block',s[10]+2.32,.46,-.19)
mix('trace',s[11],.57,-.25)
mix('slam',s[11]+1.74,.67,.19)
mix('cast',s[12],.51)
mix('invert',s[12]+1.7,.37,-.15)
mix('rift',s[13]-.3,.57)
mix('fracture',s[14]+.09,.57)
mix('end',s[14]+.54,.74)
mix('clock_fall',s[1]+.29,.58)
stereo=array('h')
for i,(l,r) in enumerate(zip(*channels)):
    amp=min(1,i/(rate*.11),(n-i)/(rate*.62))
    stereo.extend([round(31300*amp*math.tanh(t/24000)) for t in (l,r)])
stem=folder.parent/'Sequence.wav'
with wave.open(str(stem),'wb') as dst:
    dst.setparams((2,2,rate,0,'NONE',''));dst.writeframes(stereo.tobytes())
cmd=[sys.argv[1],'-hide_banner','-loglevel','error','-y','-framerate',str(fps),'-f','image2pipe','-vcodec','png','-i','pipe:0','-i',str(stem),'-map','0:v','-map','1:a','-vf',f'fade=t=in:d=0.24,fade=t=out:st={duration-.44:.4f}:d=0.44,format=yuv420p','-c:v','h264_nvenc','-preset','p5','-profile:v','high','-rc','vbr','-cq','18','-b:v','13M','-maxrate','22M','-bufsize','26M','-c:a','aac','-b:a','192k','-ar','48000','-movflags','+faststart',str(out)]
with subprocess.Popen(cmd,stdin=subprocess.PIPE) as proc:
    for frame in shots:
        proc.stdin.write(frame.read_bytes())
    proc.stdin.close()
    if proc.wait()!=0: raise RuntimeError("encode failed")
print('UT_PREVIEW',len(shots),duration,out.stat().st_size)
