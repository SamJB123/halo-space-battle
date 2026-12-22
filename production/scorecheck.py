"""Detect repeated material without assuming a bar length or exact edit grid.

Find similar log-mel shingles at 1/10 sec intervals. Confirm the offset in the
waveform with a whitening high-pass and sub-frame registration. The sfx stem
can obscure copied music so run the same check on the un-limited bed.
"""
import sys
import numpy as np
import soundfile as sf
from scipy.signal import resample_poly, fftconvolve, butter, sosfilt
from scipy.ndimage import maximum_filter

def scan(path):
    x,r=sf.read(path,always_2d=True,dtype='float32')
    fs=6000
    y=resample_poly(x.mean(axis=1),fs,r)
    step=fs//10
    spans=np.lib.stride_tricks.sliding_window_view(y,2*step)[::step]
    p=np.abs(np.fft.rfft(spans*np.hanning(2*step),axis=1))
    edges=np.unique(np.rint(np.geomspace(9,570,32)).astype(int))
    spec=np.log(.02+np.add.reduceat(p,edges,axis=1))
    spec=spec-spec.mean(axis=0)
    frames=20
    w=np.lib.stride_tricks.sliding_window_view(spec,frames,axis=0)
    v=w.reshape(len(w),-1).copy().astype('f')
    v-=v.mean(axis=1)[:,None]
    v/=np.maximum(np.linalg.norm(v,axis=1),.1)[:,None]
    k=v@v.T
    audible=np.max(np.abs(np.lib.stride_tricks.sliding_window_view(spans[:,0],frames)),axis=1)>.006
    k[~audible,:]=0;k[:,~audible]=0
    bad=np.triu((k==maximum_filter(k,size=19))&(k>.49),k=24)
    ii,jj=np.nonzero(bad)
    order=np.argsort(-k[ii,jj])
    z=sosfilt(butter(2,[210,2520],fs=fs,btype='bandpass',output='sos'),y)
    results=[]
    # The full waveform deliberately includes similar arrangements. Register
    # to a sample and compare the correlation with independently played bars.
    for ix in order[:300]:
        i,j=ii[ix],jj[ix]
        a=z[i*step:(i+frames)*step]
        b=z[(j-1)*step:(j+frames+1)*step]
        norm=np.sum(a*a)*np.sum(b*b)
        if norm<.000001:continue
        match=fftconvolve(b,a[::-1],mode='valid')/np.sqrt(norm)
        m=np.argmax(match)
        dt=(j-i-1)/10+m/fs
        results.append((float(match[m]),i/10,dt+i/10,dt,float(k[i,j])))
    results.sort(reverse=True)
    print(path,len(y)/fs,'sec, best matches: waveform similarity, first, second, offset, spectral similarity')
    seen=set()
    for conf,i,j,dt,s in results:
        if round(dt,2) in seen:continue
        print('  %5.3f  %6.2f  %7.3f  %8.4f   %.3f'%(conf,i,j,dt,s))
        seen.add(round(dt,2))
        if len(seen)>=9:break
    return results
def verify_cues():
    # Test the saved bed against the three independently decoded sources.
    # Resampling, repeating or shifting a passage breaks these sample checks.
    fs=48000
    def read(stem):
        z,r=sf.read('build/'+stem+'.wav',dtype='float32',always_2d=True)
        assert fs==r
        return z
    def frame(f):return round(f*8008/5)
    def ease(x):
        ramp=np.clip(x,0,1)
        return ramp*ramp*(3-2*ramp)
    y=read('score-dialogue')
    assert len(y)==frame(9527) and y.shape[1]==2
    x=read('original')
    def original(start,end,delay):
        i,j=round(start*fs),round(end*fs)
        error=np.max(abs(.77*x[i:j]-y[i+delay:j+delay]))
        print('Original %.3f to %.3f, %d stereo frames at 0.77 gain, residual %.8g'%(start,end,j-i,error))
        assert error<1e-6,(start,end,error)
    original(151.,178.20,round(8.4*fs))
    original(243.39,274.,frame(8490)-round(240.12*fs))
    i,j,k=round(49.98*fs),round(178.22*fs),round(8.4*fs)
    a=x[i:j];b=y[i+k:j+k]
    delta=abs(a[:,0]*b[:,1]-a[:,1]*b[:,0])
    assert np.max(delta)<1.e-6
    assert (a*b>=0).all() and (abs(b)<=.770001*abs(a)+1.e-7).all()
    assert (abs(b)>=.338*abs(a)-1.e-7).all()
    print('Verified original 49.98 to 178.22 in stereo with only gain changes.')
    # The centre lift is mono. Remove it on both channels and check the
    # underlying programme even under the piano overlap, down to rounding.
    for reel,start,finish,shift in [('02',4913*1001/30000,4913*1001/30000+57.68,-frame(4913)),
                                    ('03',71.43,170.42,frame(3480))]:
        a=read(reel+'-stereo');centre=read(reel+'-dialogue')
        first=round(start*fs)
        end=min(round(finish*fs),len(a),len(centre))
        worst=0.
        for i in range(first,end,fs):
            j=min(end,i+fs)
            samples=np.arange(i,j)
            r=samples.astype('f')/fs
            b=y[i+shift:j+shift].copy()
            m=centre[i:j]
            if reel=='02':
                u=1-.52*ease((samples/fs-206.2)/3.3)
                test=(a[i:j]+.337*m)*u.astype('f')[:,None]*2.12
                fade=ease((samples-first)/round(.33*fs))
            else:
                # Restore the overlap tail before testing the closing reel.
                coast=samples+shift-frame(8490)+round(240.12*fs)
                valid=(coast>=round(240.19*fs))&(coast<len(x))
                rise=ease((coast[valid]-round(240.19*fs))/round(.961*fs))
                b[valid]-=x[coast[valid]]*.77*rise[:,None]
                voice=ease((r-71.35)/.23)*ease((77.83-r)/.78)
                bridge=ease((r-156.71)/.83)*ease((164.72-r)/.57)
                level=np.interp(r,[71.08,76.85,78.25,82.32,89.8,99.4,101.11,116.8,121.74,
                       126.5,134,144,147,155,156.42,158,164.02,165.52,168.88],
                        [1.62,1.62,.995,1.17,1.27,1.22,.931,.92,.92,1.19,1.43,1.22,
                         .947,.927,.963,1.28,1.22,.977,.739]).astype('f')
                test=a[i:j]*level[:,None]+m*(voice*.533+bridge*.371)[:,None]
                fade=ease((samples-first)/round(.144*fs))*ease((end-1-samples)/round(3.09*fs))
            residual=np.max(abs(b-test*fade[:,None]))
            worst=max(worst,float(residual))
        print(f'Cairo {reel} at {shift:+d} samples, {end-first} frames, residual {worst:.8g}')
        assert worst<1e-6
    # Verify the final 24-bit programme as well as the source edit.
    from scipy.ndimage import maximum_filter1d, uniform_filter1d
    raw=y+read('foley')
    pk=maximum_filter1d(np.abs(raw).max(axis=1),size=3840)
    amp=uniform_filter1d(.864/np.maximum(pk,.864),size=3200)
    out=read('mix')
    error=np.max(abs(out-raw*amp[:,None]))
    print('Stereo master length',len(out),'limiter and 24-bit residual',error)
    assert error<2e-7

if __name__=='__main__':
    if '--conform' in sys.argv:
        verify_cues()
    for path in sys.argv[1:]:
        if path!='--conform':scan(path)

