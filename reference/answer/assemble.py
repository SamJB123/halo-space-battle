"""Put the two dialogue options on the unchanged HD and 4K picture.

The AAC encoder retains state even after its PCM input is back to the original.
Join during nine identical AAC packets to keep all later compressed audio exact.
Run delivery_mix.py in excerpt and HD modes before this script.
"""
import argparse
from pathlib import Path
import json
from delivery_mix import (install_tag,reserve,digest,root,folder,record,packets,
                          check_timing,ensure,check_picture,command,total,snd)

join=9411
base=root/'packets'
base.mkdir(exist_ok=True,parents=True)
def stem(kind,resolution):
    return f'The-Battle-of-Earth-{kind.title()}-{resolution}'

def make(kind,resolution):
    first=stem(kind,'HD')
    cached=base/(first+'.mp4')
    ref=base/(first+'.json')
    incoming=cached if cached.exists() else folder/(first+'.mp4')
    info=ref if ref.exists() else record/(first+'.json')
    report=json.loads(info.read_text())
    ensure(report['sha256']==digest(incoming),'Unexpected guide')
    wav=Path(report['guide'])
    ensure(digest(wav)==report['guide_sha256'],'WAV changed')
    old=Path(f'film/29-The-Battle-of-Earth-{resolution}.mp4')
    ref_hash=json.loads(Path(f'reference/kinetic/Packets-{resolution}.json').read_text())['release']
    ensure(digest(old)==ref_hash,'Wrong reference')
    h,p=packets(old,'a')
    k,q=packets(incoming,'a')
    ensure(h==k and len(p)==len(q)==14901,'AAC configuration')
    ensure(p[:8678]==q[:8678] and p[join-4:join+5]==q[join-4:join+5],'AAC overlap changed')
    target=q[:join]+p[join:]
    parts=[base/(kind+'-lead.m4a'),base/(kind+'-tail.m4a')]
    for path,src,keep in zip(parts,[incoming,old],['gte','lt']):
        if path.exists():continue
        operator=f"noise=drop='{keep}(n,{join})',setts=pts=N*1024:dts=N*1024:duration=DURATION:time_base=1/48000"
        command(['-i',src,'-map','0:a:0','-vn','-c:a','copy','-map_metadata','-1',
                 '-bsf:a',operator,'-movie_timescale','240000','-use_editlist','0',path])
    items=base/(kind+'.ffconcat')
    items.write_text("ffconcat version 1.0\n"+"".join(f"file '{p.name}'\n" for p in parts))
    name=stem(kind,resolution)
    final=folder/(name+'.mp4')
    dest=base/(name+'-joined.partial.mp4')
    count=snd(total)
    title='The Battle of Earth | '+('Permission Granted' if kind=='hood' else 'I Like Crazy')
    ensure(not final.exists() or (final==incoming and not cached.exists()),'Delivery exists')
    command(['-i',old,'-f','concat','-safe','1','-auto_convert','0','-i',items,'-map','0:v:0','-map','1:a:0',
         '-map_metadata','-1','-map_chapters','-1','-c','copy','-video_track_timescale','30000',
         '-bsf:a',"setts=pts=N*1024:dts=N*1024:duration='if(eq(N,14900),843,1024)':time_base=1/48000",
         '-movie_timescale','240000','-use_editlist','0','-movflags','+negative_cts_offsets+faststart+write_colr',
         '-metadata','title='+title,'-metadata','comment='+reserve(count),dest])
    install_tag(dest,count)
    ensure(check_timing(dest,total,False)==count,'Audio sample count')
    new_header,r=packets(dest,'a')
    ensure(new_header==h and len(r)==len(target),'Setup after assembly')
    for i,(x,y) in enumerate(zip(target,r)):
        ensure(x==y,('Wrong audio packet',i,x,y))
    config=check_picture(old,dest,0,total)
    changed=[x['pts'] for x,y in zip(p,r) if x!=y]
    ensure(min(changed)>=185*48000 and max(changed)<201*48000,'Audio change outside the airlock')
    print('Matched nine packets through join. AAC changes confined to %.6fs through %.6fs, %d packets.'%
          (min(changed)/48000,(max(changed)+1024)/48000,len(changed)),flush=True)
    report.update(reference=str(old), reference_sha256=ref_hash, mode=resolution, matching_configuration=config,
                  sha256=digest(dest),file=str(final),matching_picture_packets=total,overlap_packet=join,
                  different_audio_packets=len(changed),first_last_changed_packet_pts=[min(changed),max(changed)])
    if incoming==final and not cached.exists():
        incoming.rename(cached)
        info.rename(ref)
    ensure(not final.exists(),'Destination taken')
    dest.rename(final)
    (record/(name+'.json')).write_text(json.dumps(report,indent=2)+'\n')
    print('Ready',final,flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('kind',choices=('hood','cortana'))
    p.add_argument('resolution',choices=('HD','4K'))
    make(**vars(p.parse_args()))

