"""Regret crosses Malta. Four bars in E, played only here, following the
125 BPM pickup. No clips, patterns or drum samples from the music edited in.
Two lower string choirs, bowed harmonics, muted skins and a suspended plate.
"""
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve
fs=48000
def arc():
    beat=.48
    pad=.96
    duration=16*beat
    rng=np.random.default_rng(143)
    t=np.arange(round((pad+duration+2.4)*fs))/fs-pad
    y=np.zeros((len(t),2))
    def fade(x):
        x=np.clip(x,0,1)
        return x*x*(3-2*x)
    def env(begin,end,a,r):
        return fade((t-begin)/a)*fade((end-t)/r)
    def draw(sig,pan):
        y[:,0]+=sig*np.sqrt((1-pan)*.5)
        y[:,1]+=sig*np.sqrt((1+pan)*.5)
    def wash(lo,hi,order=2):
        h=butter(order,(lo,hi),fs=fs,btype='bandpass',output='sos')
        p=sosfilt(h,rng.normal(size=len(t)))
        return p/np.std(p)
    def sine(f):return np.sin((2*np.pi/fs)*np.cumsum(f)+rng.uniform(-np.pi,np.pi))
    def choir(note,start,stop,vol,pan,attack,release,voices=5):
        # Fundamental and harmonics share the player's bow and finger. Apply
        # detuning within each desk before summing the richer partials.
        f=440*2**((note-69)/12)
        for i in range(voices):
            lfo=np.sin(2*np.pi*t*rng.uniform(4.4,5.93)+rng.uniform(-np.pi,np.pi))
            drift=rng.uniform(.78,1.6)*np.sin(2*np.pi*t*rng.uniform(.23,.71)+rng.uniform(-np.pi,np.pi))
            detune=rng.uniform(-6.5,6.5)+lfo*rng.uniform(2,7)+drift
            phase=(2*np.pi/fs)*np.cumsum(f*(1+.00057762*detune))+rng.uniform(0,2*np.pi)
            sig=np.sin(phase)
            for n in range(2,min(15,int(4600/f))):
                tone=(1.02/n**.91)*rng.uniform(.41,1.46)
                if n*f>1860:tone*=.38
                sig+=tone*np.sin(n*phase+rng.uniform(0,2*np.pi))
            attack_i=attack*rng.uniform(.77,1.31)
            weight=env(beat*start+rng.uniform(-.057,.063),beat*stop,attack_i,release)
            draw(sig*(1+.11*drift)*weight*vol/np.sqrt(voices),np.clip(pan+rng.uniform(-.32,.32),-.96,.96))
    # Carry the third of the outgoing phrase over the point of view change.
    # Invert the rising interval as the massive stern clears the station.
    choir(28,-1.5,16.43,.038,-.03,.73,1.04,3)
    choir(40,-1.5,16.9,.037,.19,.71,1.11)
    choir(47,-1,8.2,.025,.16,.82,1.26)
    choir(55,-.94,5.4,.018,-.39,.99,1.53)
    choir(62,-.73,4.92,.014,.47,.67,1.66)
    choir(52,2.6,13,.018,-.57,1.31,1.61)
    choir(54,3.2,9.4,.016,-.33,1.2,1.31)
    choir(48,6.16,12.63,.024,.53,.91,.87)
    choir(55,6.86,14.9,.019,.26,.96,1.31)
    choir(59,7.5,16.8,.021,-.37,1.31,.97)
    choir(62,9.3,15,.015,.53,1.07,1.49)
    choir(64,10.17,17.31,.018,-.21,1.82,.96)
    choir(47,10.88,16.8,.028,-.09,.82,.84)
    choir(54,12.5,16.4,.018,.07,.79,1)
    for pan in [-.78,.78]:
        k=wash(2400,12300)*.005+wash(730,9700)*.007
        for j in range(13):
            k+=.0017*sine(rng.uniform(900,5348)+wash(9,91)*17)
        crash=env(-.016,4,.057,2.1)*np.exp(-np.maximum(t,0)*1.1)
        draw(k*(crash+env(5.42,8.48,2.3,.83)),pan)
        draw(wash(30,160)*.011*env(-.53,8.5,1.36,1.34),pan)
    # A heartbeat becomes a short, accelerating timpani pickup. Keep the
    # last eighth empty for the entrance of the recorded drums.
    mallet=wash(70,413)+.38*wash(210,1200)+.093*wash(590,5300)
    for b,loud,root,pan in [(0,1.15,41.2,0),(.5,.26,61.74,-.19),(3,.44,82.4,.19),
                       (4,.92,41.2,.06),(6.5,.32,61.74,-.29),(7,.51,82.4,.31),
                       (8,.92,41.2,0),(9.5,.48,61.74,.18),(10,.63,82.4,-.2),
                       (11.5,.49,61.74,.22),(12,.97,41.2,0),(13,.65,82.4,-.32),
                       (13.5,.38,82.4,.28),(14,.82,61.74,.13),(14.5,.45,82.4,-.31),(15,.99,41.2,-.07)]:
        dt=np.maximum(0,t-beat*b)
        strike=fade(dt/.004)*fade((1.64-dt)/.63)
        press=root*(1+.83*np.exp(-dt*43)+.17*np.exp(-dt*9))
        drum=.145*sine(press)*np.exp(-dt*5.6)
        drum+=.071*sine(press*1.512)*np.exp(-dt*6.8)
        drum+=.041*sine(press*2.139)*np.exp(-dt*7.3)
        drum+=mallet*.101*np.exp(-dt*22)
        draw(drum*strike*loud,pan)
    # Short early reflections, then a stereo diffuse tail.
    for j in range(2):
        q=t[:fs*2]+pad
        ir=wash(82,5820)[:len(q)]*np.exp(-q*2.82)*fade((q-.031)/.07)
        ir*=.54/np.linalg.norm(ir)
        for ms,level in [(29,.158),(51,-.117),(86,.142)]:ir[ms*48+465*j]+=level
        y[:,j]+=fftconvolve(y[:,j],ir)[:len(y)]
    return y.astype('f'),pad
if __name__=='__main__':
    import soundfile as sf
    y,pad=arc()
    sf.write('build/regret.wav',y,fs,subtype='FLOAT')
    print(np.std(y),abs(y).max())
