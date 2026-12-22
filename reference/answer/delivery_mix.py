"""Build dialogue edits without touching the finished picture.

From the project root, run airlock.py first. Pass an existing take (e.g. b),
a speaker and a mode. The clips use whole closed groups from the HD release.
The full uploads preserve every encoded video packet, including timestamp.
"""
from pathlib import Path
import sys
import argparse
import json
import subprocess as sp
import numpy as np
import soundfile as sf
sys.path.insert(0,'production')
from delivery import reserve,install_tag
from verify_delivery import check_timing,ensure,probe
from master import digest
from airlock import root,start,end,fs,at

record=Path('reference/answer')
folder=Path('film/30-Dialogue')
folder.mkdir(exist_ok=True,parents=True)
total=9527
titles={'hood':'01-Permission-Granted','cortana':'02-I-Like-Crazy'}
def snd(f):
    return (f*8008+2)//5

def packets(p,track='v'):
    data=probe(p,['-select_streams',track+':0','-show_packets','-show_streams','-show_data_hash','sha256',
                  '-show_entries','packet=pts,dts,duration,size,flags,data_hash:stream=extradata_hash'])
    return data['streams'][0]['extradata_hash'],data['packets']

def check_picture(old,new,first,last):
    a,p=packets(old)
    b,q=packets(new)
    ensure(a==b and len(p)==total and len(q)==last-first, 'Video count or setup changed')
    for j, (oldpkt, newpkt) in enumerate(zip(p[first:last],q)):
        target=dict(oldpkt,pts=oldpkt['pts']-1001*first,dts=oldpkt['dts']-1001*first)
        ensure(target==newpkt,('Picture or timing changed',j+first,oldpkt,newpkt))
    print('Matched all',len(q),'H.264 packet hashes, sizes, flags, PTS, DTS and durations.',flush=True)
    return a

def cut(take,kind):
    mix,rate=sf.read('build/mix.wav',dtype='int32')
    chunk,r=sf.read(root/(take+'-'+kind+'-review.wav'),dtype='int32')
    ensure(rate==r==fs and len(mix)==snd(total) and len(chunk)==at(end-start),'Bad audio length')
    local=mix[at(start):at(end)]
    altered=np.any(local!=chunk,axis=1)
    where=np.flatnonzero(altered)
    i=at(start)+int(where.min())
    j=at(start)+int(where.max())+1
    ensure(i>=at(185.135) and j<=at(201.05) and j>at(200),'Unexpected mix range')
    changed=int(altered.sum())
    local[:]=chunk
    print('Changed',changed,'stereo samples in [%.6f, %.6f)'%(i/fs,j/fs),flush=True)
    return mix,[i,j]

def command(p):
    sp.run(['ffmpeg','-nostdin','-loglevel','error','-xerror','-n',*p],check=True)

def render(take,kind,mode):
    excerpt=mode=='excerpt'
    tag='HD' if excerpt else mode
    first,last=(5383,6193) if excerpt else (0,total)
    film=Path(f'film/29-The-Battle-of-Earth-{tag}.mp4')
    name=titles[kind] if excerpt else f'The-Battle-of-Earth-{kind.title()}-{tag}'
    final=folder/(name+'.mp4')
    ensure(not final.exists(),('Already released',final))
    draft=root/(take+'-'+name+'.partial.mp4')
    stamps=json.loads(Path('reference/kinetic/Packets-'+tag+'.json').read_text())
    ensure(stamps['release']==digest(film),'The earlier release changed')
    count=snd(last-first)
    mix,interval=cut(take,kind)
    if excerpt:
        track=mix[snd(first):snd(first)+count].astype(np.float64)/2147483648
        m,n=snd(7),snd(12)
        track[:m]*=np.sin(np.linspace(0,np.pi/2,m)[:,None])**2
        track[-n:]*=np.cos(np.linspace(0,np.pi/2,n)[:,None])**2
        wav=root/(take+'-'+kind+'-excerpt.wav')
        sf.write(wav,track,fs,subtype='PCM_24')
    else:
        wav=folder/f'The-Battle-of-Earth-{kind.title()}.wav'
        if not wav.exists():sf.write(wav,mix,fs,subtype='PCM_24')
        saved,rate=sf.read(wav,dtype='int32')
        ensure(rate==fs and np.array_equal(mix,saved),'WAV differs from the intended mix')
        del saved
    del mix
    trim=[]
    if excerpt:
        origin=first*1001
        trim=['-bsf:v',f"noise=drop='lt(n,{first})+gte(n,{last})',setts=pts=PTS-{origin}:dts=DTS-{origin}:duration=1001:time_base=1/30000"]
    title='The Battle of Earth | '+('Permission Granted' if kind=='hood' else 'I Like Crazy')
    command(['-i',film,'-i',wav,'-map','0:v:0','-map','1:a:0','-map_metadata','-1','-map_chapters','-1',
        '-c:v','copy',*trim,'-video_track_timescale','30000','-af',f'atrim=end_sample={count},asetpts=PTS-STARTPTS',
        '-c:a','aac','-profile:a','aac_low','-b:a','384k','-ar','48000','-ac','2','-bsf:a',"noise=drop='eq(n,0)'",
        '-movie_timescale','240000','-use_editlist','0','-movflags','+negative_cts_offsets+faststart+write_colr',
        '-metadata','title='+title,'-metadata','comment='+reserve(count),draft])
    install_tag(draft,count)
    ensure(check_timing(draft,last-first,False)==count,'Duration')
    config=check_picture(film,draft,first,last)
    status=dict(edition=30,take=take,speaker=kind,mode=mode,frames=last-first,first=first,stop=last,
                reference=str(film),reference_sha256=stamps['release'],file=str(final),sha256=digest(draft),
                guide=str(wav),guide_sha256=digest(wav),changed_sample_interval=interval,matching_picture_packets=last-first,
                matching_configuration=config,pcm_frames=count)
    if not excerpt:
        a,p=packets(film,'a')
        b,q=packets(draft,'a')
        ensure(a==b and len(p)==len(q)==14901,'AAC configuration')
        different=[]
        for one,two in zip(p,q):
            ensure(all(one[v]==two[v] for v in ('pts','dts','duration')),'AAC timing')
            if one['data_hash']!=two['data_hash']:different.append(one['pts'])
        ensure(len(different)>0,'No changed audio')
        status['different_audio_packets']=len(different)
        status['first_last_changed_packet_pts']=[min(different),max(different)]
        print('New AAC packets',len(different),'from %.6f to %.6f'%(min(different)/fs,max(different)/fs),flush=True)
    ensure(not final.exists(),'Output collision')
    draft.rename(final)
    (record/(name+'.json')).write_text(json.dumps(status,indent=2)+'\n')
    print('Ready',final,flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('take',type=str)
    p.add_argument('kind',choices=list(titles))
    p.add_argument('mode',choices=['excerpt','4K','HD'])
    args=p.parse_args()
    ensure(args.take.isalnum(),'Bad take')
    render(**vars(args))

