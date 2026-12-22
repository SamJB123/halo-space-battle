"""Alternate airlock dialogue for the completed 29 master.

Run in the project directory. All sound is from the film or supplied reel 03.
Only render new audio. The 29 master and its mix are never written.
"""
from pathlib import Path
import argparse
import math
import subprocess as sp
import numpy as np
import soundfile as sf
from scipy import signal, ndimage

root = Path("build/answer")
root.mkdir(exist_ok=True, parents=True)
fs = 48000
start, end = 179, 206
offset = 3480*1001/30000
f = 1001/30000

def at(t):
    return round(t*fs)

def db(x):
    return 10.**(x/20.)

def smooth(u):
    u=np.clip(u,0,1)
    return u*u*(3-2*u)

def window(t,a,b,r=.05,d=.08):
    return smooth((t-a)/r)*smooth((b-t)/d)

def sweep(t, points):
    out = np.full_like(t, points[0][1], dtype=np.float64)
    for (a,low), (b,high) in zip(points,points[1:]):
        local = (t>=a)&(t<b)
        out[local]=low+(high-low)*smooth((t[local]-a)/(b-a))
    out[t>=points[-1][0]]=points[-1][1]
    return out

def band(x, cut, btype='lowpass', order=2):
    filt=signal.butter(order,cut,fs=fs,btype=btype,output='sos')
    return signal.sosfiltfilt(filt,x,axis=0)

def load(path,a,b):
    arr,rate=sf.read(path,start=at(a),stop=at(b))
    assert rate==fs and len(arr)==at(b)-at(a)
    return arr

def get_reel():
    file=root/'source.wav'
    if not file.exists():
        sp.run(['ffmpeg','-v','error','-nostdin','-n','-i','03_Cairo_Closing_1080p.mp4','-map','0:a:0',
                '-vn','-ar','48000','-t','92','-c:a','pcm_f32le',file],check=True)
    x=load(file,0,92)
    assert x.shape==(fs*92,6)
    assert np.max(np.abs(x[:,2]-load('build/03-dialogue.wav',0,92)))<2e-6
    return x

def focus(x, amount):
    # The same Cortana recording is on L, R and C. Prefer time/frequency
    # components they share to hold down the latch and dolly on C.
    # Retain a floor to avoid a watery noise gate in the breath and sibilants.
    n=1536
    opts=dict(nperseg=n,noverlap=n-192,fs=fs)
    z=signal.stft(np.array([x[:,2],x[:,0],x[:,1]]),**opts)[2]
    centre,left,right=z
    front=.5*(left+right)
    def blur(v):return ndimage.gaussian_filter(v,(1.1,2.35))
    shared=blur((front*centre.conj()).real)
    diff=blur(np.abs(front-centre)**2)
    strength=blur(np.abs(centre)**2)
    mask=(np.maximum(shared,0)+.015*strength)/(np.maximum(shared,0)+.7*diff+.08*strength+1.e-12)
    mask=np.clip(1-amount+amount*mask*1.14,0,1)
    return signal.istft(centre*mask,**opts)[1][:len(x)]

def limit(a):
    peak=ndimage.maximum_filter1d(np.max(abs(a),axis=1),size=3840)
    amp=ndimage.uniform_filter1d(.864/np.maximum(peak,.864),size=3200)
    print("peak before",np.max(abs(a)).round(4),"limiter dB",round(20*np.log10(amp.min()),3))
    return a*amp[:,None]

def clipped_dialogue(reel):
    # Separate edits retain the breaths within each line. No voice synthesis,
    # pitch correction, speech stretching or retiming of the instrumental bed.
    t=np.arange((end-start)*fs)/fs+start
    stems={}
    def entry(name,a,b,place,gain,hp=74,amount=0,fade=(.033,.07),shape=None):
        frag=reel[at(a):at(b)]
        times=np.arange(len(frag))/fs+a
        raw=focus(frag,amount) if amount else frag[:,2].copy()
        raw=band(raw,hp,'highpass')
        raw+=.135*band(raw,1650,'highpass',1)
        if shape: raw*=db(sweep(times,shape))
        raw*=window(times,a,b,*fade)*db(gain)
        pos=at(place)-at(start)
        assert pos>=0 and pos+len(raw)<len(t)
        channel=np.zeros(len(t))
        channel[pos:pos+len(raw)] = raw
        stems[name]=channel
        return raw
    # Leave the final shield hit intact. Let the next word come out of the decay.
    p=185.435
    entry('request',21.963,24.155,p,1.9,79,fade=(.017,.087),
          shape=[(21.963,1.7),(22.26,1.4),(22.41,-4.0),(22.60,-4.0),(22.72,.6),(23.94,.6)])
    entry('purpose',24.17,25.94,p+24.17-21.963,.3,69,fade=(.060,.031))
    entry('bomb',25.906,28.46,p+25.906-21.963,.3,86,fade=(.034,.16))
    entry('permission',29.34,30.68,192.077,.15,69,fade=(.090,.16))
    # In the second version the louder cable noises beneath Cortana are
    # local to the centre of the mix. Filter only that part of her speech.
    q=186.056
    entry('know',47.29,49.72,q,6.6,117,.29,fade=(.095,.11))
    entry('stay',49.74,51.25,q+49.74-47.29,1.25,74,fade=(.045,.060))
    entry('both',51.203,52.585,q+51.203-47.29,5.1,150,.947,fade=(.039,.106))
    entry('crazy',53.218,54.381,q+53.218-47.29,5.2,129,.885,fade=(.115,.155))
    # Give the pressure release its own downbeat before the first syllable.
    entry('just',71.607,72.943,194.935,6.54,138,.89,fade=(.103,.092))
    # Miss on the first glint of the gold visor. Match the first word of the
    # answer to the close-up. The last consonant leads the next knock.
    shift=offset+191*f
    entry('miss',74.08,75.495,74.08+offset+201*f,7.85,116,.1,fade=(.124,.140))
    entry('answer',76.18,77.218,76.18+shift,.95,57,fade=(.073,.093))
    return stems

def atmosphere(original,reel,t):
    # Use the undialogued pair of reel 03 at its original sample positions.
    # Keep the 29 audio through the hit. The strings enter over its real decay.
    result=original.copy()
    first=at(185.195)-at(start)
    last=at(77.317+offset)-at(start)
    r=t[first:last]-offset
    pair=reel[first+at(start-offset):last+at(start-offset),4:6].copy()
    fx=load('build/foley.wav',start,end)[first:last]
    score=load('build/score-dialogue.wav',start,end)[first:last]
    ring=score.copy()
    ring[r>=71.43]=0
    lift=pair*db(4.8)*smooth((r+offset-185.195)/.99)[:,None]
    blend=smooth((r-77.224)/.093)[:,None]
    result[first:last]=lift*(1-blend)+fx+ring+blend*score
    return result

def stage(base,voices,t,variant):
    return base+voices[:,None]

def build(variant,version,stems,base,mix,t):
    approach=['request','purpose','bomb','permission'] if variant=='hood' else ['know','stay','both','crazy']
    names=approach+['just','miss','answer']
    line=sum(stems[name] for name in names)
    patch=stage(base,line,t,variant)
    res=limit(patch)
    # Restrict the new master to the approach and close-up. Surround
    # it with the original 24-bit samples, including all of the launch.
    alpha=window(t,185.16,200.83,.032,.2)[:,None]
    final=mix+alpha*(res-mix)
    assert np.isfinite(final).all() and np.max(abs(final))<.87
    fn=root/(version+'-'+variant)
    sf.write(str(fn)+'-voices.wav',line,fs,subtype='FLOAT')
    sf.write(str(fn)+'-review.wav',final,fs,subtype='PCM_24')
    print(fn, 'peak', round(np.max(abs(final)),4))
    for name in names:
        sel=np.flatnonzero(np.abs(stems[name])>.003)
        left=sel[0];right=sel[-1]+1
        def rms(v):return 10*np.log10(np.mean(v*v)+1.e-15)
        voice=line[left:right]
        back=patch[left:right]-voice[:,None]
        print('%-12s %.3f through %.3f, voice %5.1f, bed %5.1f'%(name,t[left],t[right-1],rms(voice),rms(back)))

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('version')
    args=parser.parse_args()
    assert args.version.isalnum()
    reel=get_reel()
    mix=load('build/mix.wav',start,end)
    t=np.arange(len(mix))/fs+start
    stems=clipped_dialogue(reel)
    base=atmosphere(mix,reel,t)
    sf.write(root/(args.version+'-clean.wav'),base,fs,subtype='FLOAT')
    for choice in ['hood','cortana']:
        build(choice,args.version,stems,base,mix,t)

