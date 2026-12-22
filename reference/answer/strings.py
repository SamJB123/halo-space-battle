"""Only restore the lead-in to the supplied orchestral cue.
Keep every voice, effect, edit, clock and the rest of edition 29 in place.
"""
from pathlib import Path
import numpy as np
import soundfile as sf
from airlock import get_reel,fs,offset,smooth,at,root,db

def bridge(gain=4.8,entry=185.152,rise=1.03):
    x=get_reel()
    original,rate=sf.read('build/mix.wav',dtype='float64')
    assert rate==fs and len(original)==15258443
    first=at(entry)
    lock=at(offset+71.43)
    end=lock+at(.144)
    start=first-at(offset)
    duration=end-first
    # This is the same 48 kHz cue that will be present at full gain at
    # the end of the existing crossfade. The two surrounds at these times
    # carry the orchestra without the foreground footfalls and switches.
    strings=x[start:start+duration,4:6].copy()
    assert first-start==5573568 and end<at(187.7)
    envelope=smooth(np.arange(duration)/at(rise))
    envelope[-at(.144):]*=1-smooth(np.arange(at(.144))/at(.144))
    delta=db(gain)*envelope[:,None]*strings
    current,rate=sf.read('build/score-dialogue.wav',start=first,stop=end)
    result=original.copy()
    result[first:end]+=delta
    assert np.max(abs(result[first:end]))<.864
    assert np.array_equal(result[:first],original[:first]) and np.array_equal(result[end:],original[end:])
    return result,original,current,current+delta,first,end

def levels(x):
    return 10*np.log10(np.mean(x*x,axis=1)+1e-18)

def build(label,k,start,rise,save=False):
    y,old,a,b,i,j=bridge(k,start,rise)
    print('Gain and rise',k,rise,'effect interval',i,j,i/fs,j/fs)
    print('Peak in patch',np.abs(y[i:j]).max())
    print('100ms minimum music level, dBFS',end=' ')
    for v in (a,b):
        bins=v[:len(v)//4800*4800].reshape(-1,4800*2)
        print(round(levels(bins).min(),3),end=' ')
    print()
    sf.write(root/(label+'-handoff.wav'),y[at(182):at(198)],fs,subtype='PCM_24')
    sf.write(root/(label+'-music.wav'),b,fs,subtype='PCM_24')
    if save:
        path=root/'Original-dialogue.wav'
        sf.write(path,y,fs,subtype='PCM_24')
        chk=sf.read(path)[0]
        changed=np.flatnonzero(np.any(chk!=old,axis=1))
        print('PCM sample range',changed[0],changed[-1]+1,'of',len(chk),'stereo pairs')
        assert np.array_equal(old[:i],chk[:i]) and np.array_equal(old[j:],chk[j:])
        assert np.max(abs(chk-y))<=2**-23
        print('Both channels unchanged through the shield strike, and from',j/fs,'to the end.')
if __name__=='__main__':
    build('early',4.8,185.152,1.03,save=True)

