"""Create the revised AAC in isolation. The full programme uses the
same AAC parameters as the 29 delivery. Only insert a short passage."""
from delivery_mix import command,root,record,packets,probe,check_timing,digest,install_tag,reserve,snd,total
from pathlib import Path
import json
import numpy as np
from strings import build

old=Path('film/29-The-Battle-of-Earth-HD.mp4')
wav=root/'Original-dialogue.wav'
track=root/'music-only.m4a'
count=snd(total)
def create():
    build('early',4.8,185.152,1.03,save=True)
    if not track.exists():
        temp=root/'music-only.partial.m4a'
        command(['-i',wav,'-map','0:a:0','-map_metadata','-1','-af',f'atrim=end_sample={count},asetpts=PTS-STARTPTS',
            '-c:a','aac','-profile:a','aac_low','-b:a','384k','-ar','48000','-ac','2',
            '-bsf:a',"noise=drop='eq(n,0)'",'-movie_timescale','240000','-use_editlist','0',
            '-movflags','+faststart','-metadata','comment='+reserve(count),temp])
        install_tag(temp,count)
        temp.rename(track)
    x,a=packets(old,'a')
    y,b=packets(track,'a')
    assert x==y and len(a)==len(b)==14901
    eq=np.asarray([u==v for u,v in zip(a,b)])
    k=np.flatnonzero((np.arange(len(eq))>=8795)&eq)
    print('Earliest change',np.flatnonzero(~eq)[0],'first candidates for exact overlap')
    print([(int(z[0]),int(z[-1]),round(float(z[0])*1024/48000,4),len(z)) for z in np.split(k,1+np.flatnonzero(np.diff(k)>1)) if len(z)>=2][:12])
    print('Before and after 187.69', ''.join(('.' if u else 'X') for u in eq[8790:8870]))
if __name__=='__main__':create()

