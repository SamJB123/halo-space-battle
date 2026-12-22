"""Measure the original edit's musical accents. Values are in seconds from first picture."""
import numpy as np
from scipy.signal import find_peaks
import soundfile as sf
s,fs=sf.read("build/original.wav",dtype='float32')
s=s.mean(axis=1)
n=4096;hop=480
w=np.hanning(n)
d=np.lib.stride_tricks.sliding_window_view(s,n)[::hop]
f=np.vstack([np.abs(np.fft.rfft(x*w,axis=1)[:,:680]) for x in np.array_split(d,90)])
db=lambda x:20*np.log10(np.maximum(1e-8,x/n))
bass=db(np.linalg.norm(f[:,1:12],axis=1))
vol=db(np.linalg.norm(f,axis=1))
flux=np.maximum(0,np.diff(np.log1p(f),n=1,axis=0)).sum(axis=1)
peaks=find_peaks(flux,distance=24,prominence=5)[0]
t=(peaks*hop+n/2)/fs
for i in range(49,269,10):
    arr=peaks[(t>=i)&(t<i+10)]
    loud=np.sort(arr[np.argsort(-flux[arr])[:7]])
    print('%3d'%i,'vol%3d bass%3d'%(round(np.mean(vol[i*100:i*100+1000])),round(np.mean(bass[i*100:i*100+1000]))),' '.join(f'{(j*hop+n/2)/fs:.2f}({flux[j]:.0f})' for j in loud))
np.savetxt('reference/accents.csv',np.c_[t,flux[peaks],vol[peaks],bass[peaks]],fmt='%.3f',delimiter=',',header='seconds,flux,level,bass')
