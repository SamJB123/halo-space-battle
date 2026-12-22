"""Keep the approved dialogue timing and restore only the music lead-in.

Use lead_in.py then this script. All picture samples in the full uploads are
copied, with their original clocks. Return to the original encoded audio in
the middle of a group of seven identical AAC packets at the first line.
"""
import argparse, json
import numpy as np
import soundfile as sf
from pathlib import Path
from delivery_mix import command,packets,check_timing,check_picture,snd,total,install_tag,reserve,root,record,digest
from lead_in import wav,track

work=root/'continuity'
work.mkdir(exist_ok=True,parents=True)
join=8806
def audio_parts():
    parts=[work/'opening.m4a',work/'dialogue.m4a']
    for source,dest,key in zip([track,Path('film/29-The-Battle-of-Earth-HD.mp4')],parts,['gte','lt']):
        if dest.exists():continue
        command(['-i',source,'-map','0:a:0','-vn','-map_metadata','-1','-c:a','copy',
            '-bsf:a',f"noise=drop='{key}(n,{join})',setts=pts=N*1024:dts=N*1024:duration=DURATION:time_base=1/48000",
            '-movie_timescale','240000','-use_editlist','0',dest])
    listing=work/'continuity.ffconcat'
    listing.write_text('ffconcat version 1.0\n'+''.join(f"file '{a.name}'\n" for a in parts))
    return listing

def build(mode):
    short=mode=='clip'
    size='HD' if short else mode
    src=Path(f'film/29-The-Battle-of-Earth-{size}.mp4')
    stamp=json.loads(Path(f'reference/kinetic/Packets-{size}.json').read_text())
    assert digest(src)==stamp['release']
    dst=Path('film/31a-Cairo-Approach.mp4' if short else f'film/31-The-Battle-of-Earth-{size}.mp4')
    tmp=work/(dst.stem+'.partial.mp4')
    assert not dst.exists()
    first,last=(5383,6193) if short else (0,total)
    n=last-first
    count=snd(n)
    copy=['-c:v','copy','-video_track_timescale','30000']
    if short:
        excerpt=work/'review.wav'
        data,rate=sf.read(wav,start=snd(first),frames=count)
        assert len(data)==count and rate==48000
        data[:snd(7)]*=np.sin(np.linspace(0,np.pi/2,snd(7))[:,None])**2
        data[-snd(12):]*=np.cos(np.linspace(0,np.pi/2,snd(12))[:,None])**2
        sf.write(excerpt,data,rate,subtype='PCM_24')
        inputs=['-i',excerpt]
        copy+=['-bsf:v',f"noise=drop='lt(n,{first})+gte(n,{last})',setts=pts=PTS-{first*1001}:dts=DTS-{first*1001}:duration=1001:time_base=1/30000",
               '-c:a','aac','-profile:a','aac_low','-b:a','384k','-ar','48000','-ac','2','-bsf:a',"noise=drop='eq(n,0)'"]
    else:
        inputs=['-f','concat','-safe','1','-auto_convert','0','-i',audio_parts()]
        copy+=['-c:a','copy','-bsf:a',"setts=pts=N*1024:dts=N*1024:duration='if(eq(N,14900),843,1024)':time_base=1/48000"]
    command(['-i',src,*inputs,'-map','0:v:0','-map','1:a:0','-map_metadata','-1','-map_chapters','-1',
          *copy,'-movie_timescale','240000','-use_editlist','0','-movflags','+negative_cts_offsets+faststart+write_colr',
          '-metadata','title=The Battle of Earth | A Fan Remaster','-metadata','comment='+reserve(count),tmp])
    install_tag(tmp,count)
    assert check_timing(tmp,n,False)==count
    head=check_picture(src,tmp,first,last)
    info=dict(file=str(dst),reference=str(src),reference_hash=stamp['release'],matching_video_packets=n,
              video_config=head,start=first,stop=last,pcm_frames=count,release_hash=digest(tmp),
              mix_sha256=digest(excerpt if short else wav))
    if not short:
        h,p=packets(src,'a')
        g,q=packets(track,'a')
        b,r=packets(tmp,'a')
        assert h==g==b and len(p)==len(q)==len(r)==14901
        assert p[join-3:join+4]==q[join-3:join+4]
        assert q[:join]+p[join:]==r
        assert all(all(x[k]==y[k] for k in ('pts','dts','duration')) for x,y in zip(p,r))
        changed=[j for j,(x,y) in enumerate(zip(p,r)) if x!=y]
        lo,hi=changed[0],changed[-1]+1
        assert lo>=8678 and hi<=8803 and p[hi:]==r[hi:]
        print('Changed',len(changed),'AAC packets. First',lo,'end',hi)
        print('Original audio packets outside %.6f to %.6f seconds, identical PTS and lengths throughout.'%(lo*1024/48000,hi*1024/48000))
        info.update(audio_packets=len(p),changed_aac_packets=len(changed),first_changed=lo,first_unchanged=hi,
                    common_packets_at_join=7)
    assert not dst.exists()
    tmp.rename(dst)
    (record/('Music-'+mode+'.json')).write_text(json.dumps(info,indent=2)+'\n')
    print('Ready',dst,flush=True)

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('mode',choices=('clip','4K','HD'))
    build(parser.parse_args().mode)

