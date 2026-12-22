"""Verify both ends of each re-render and the frame-level grade at Cairo.
Re-run with 'clip' after the short version is encoded and 'film' after delivery.
"""
import sys,json,subprocess as sp
from pathlib import Path
from functools import lru_cache
import numpy as np
from conform import previous,final,m,ranges
from shadow import readout
here=Path('reference/kinetic')
def measure(which):
    labels={'clip':['film/29a-The-Catch.mp4'],'film':[f'film/29-The-Battle-of-Earth-{k}.mp4' for k in ('HD','4K')]}
    samples=[]
    for fn in labels[which]:
        left,wing=readout(Path(fn),5800 if which=='clip' else 0)
        print(fn)
        for name,lo,d in [('casing',6128,left),('wing',6134,wing)]:
            jump=np.abs(np.diff(d)).max()
            print(name,'first',lo,'luma',np.round(d,2),'largest step %.3f'%jump)
            assert jump<4 and np.all((d>8)&(d<31)),(name,d)
        samples.append((left,wing))
    return samples
@lru_cache(maxsize=8)
def index(p):
    data=sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_packets','-show_entries','packet=pos,size','-of','json',p])
    return json.loads(data)['packets']
def read(p,i,tag):
    item=index(p)[i]
    with p.open('rb') as stream:
        stream.seek(int(item['pos']))
        block=stream.read(int(item['size']))
        assert block[4:8]==b'icpf'
    file=Path('build/kinetic/inspection')/('join-'+tag+'.icpf')
    file.write_bytes(block)
    return np.frombuffer(sp.check_output(['ffmpeg','-v','error','-nostdin','-xerror','-f','image2',
        '-pattern_type','none','-c:v','prores','-i',file,'-frames:v','1',
        '-pix_fmt','yuv422p10le','-f','rawvideo','-']),dtype=np.uint16)
def compare(f):
    lo,hi=next((lo,hi) for lo,hi in m.spans() if lo<=f<hi)
    u,v=[read(root/f'{lo:05}-{hi:05}.mov',f-lo,root.name) for root in (previous,final)]
    assert len(u)==len(v)==3840*1608*2
    dy=np.abs(u.astype('f')-v.astype('f'))
    rms=np.sqrt(np.mean(dy**2))
    psnr=20*np.log10(1023/rms) if rms>0 else np.inf
    # The tiny return to the ship is an intended new background on a cut.
    print(f,'absolute mean %.6f, peak %.0f, RMS %.6f, PSNR %.3f'%(dy.mean(),dy.max(),rms,psnr),flush=True)
    return rms
if __name__=='__main__':
    mode=sys.argv[1]
    if mode in ('clip','film'):measure(mode)
    else:
        tag=int(mode)
        start,end=ranges[tag]
        # Include the sides of any span with a shared continuation.
        for f in {start,end-1}:
            assert compare(f)<2,(f,'check junction')
        if tag==1:
            left,wing=readout(final/'06070-06285.mov',6070)
            print('ProRes','casing',left,'wing',wing)
            assert max(np.abs(np.diff(x)).max() for x in (left,wing))<4
        print('Passed',start,end)

