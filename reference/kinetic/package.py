"""Replace whole closed GOPs covering revised ProRes reels. Source packets and
timestamps must be identical elsewhere, including all AAC packets."""
import argparse,sys,subprocess as sp,json,hashlib
from pathlib import Path
sys.path.insert(0,'production')
import master as m,delivery as d,verify_delivery as check
from conform import ranges
if not __debug__:raise RuntimeError('Packet comparisons require assertions')
N=9527
S=(N*8008+2)//5
fps=30000/1001
here=Path("reference/kinetic")
def probe(path,s='v'):
    opts=['-select_streams',s+':0','-show_packets','-show_streams','-show_data_hash','sha256',
          '-show_entries','packet=pts,dts,duration,size,flags,data_hash:stream=extradata_hash']
    info=check.probe(path,opts)
    return info['streams'][0]['extradata_hash'],info['packets']
def ff(args):
    sp.run(['ffmpeg','-nostdin','-v','error','-xerror','-y',*args],check=True)
def split(src,dest,lo,hi):
    start=lo*1001
    bsf=(f"noise=drop='lt(n,{lo})+gte(n,{hi})',setts=pts=PTS-{start}:dts=DTS-{start}:"
          "duration=1001:time_base=1/30000")
    ff(['-i',src,'-map','0:v','-c:v','copy','-bsf:v',bsf,'-video_track_timescale','30000',
        '-movie_timescale','240000','-use_editlist','0','-movflags','+negative_cts_offsets+write_colr',dest])
def shifted(packets,start):
    return [dict(p,pts=p['pts']+start*1001,dts=p['dts']+start*1001) for p in packets]
def equal(a,b,label):
    assert len(a)==len(b),(label,len(a),len(b))
    for i,(x,y) in enumerate(zip(a,b)):
        if x!=y:raise AssertionError((label,i,x,y))
def encode_insert(file,lo,hi,hd,base):
    # Clip cleanly in the intra-frame mezzanine. Independently verify the
    # exact sequence of ProRes packets before making an H.264 encode.
    m.ROOT=Path('build/project35')
    seg=[(a,b) for a,b in m.spans() if lo<b and hi>a]
    start=seg[0][0]
    pieces=[m.verify(m.part(a,b),a,b,False) for a,b in seg]
    listing=base/(file.stem+'.ffconcat')
    listing.write_text("ffconcat version 1.0\n"+"".join("file '"+str(s.resolve())+"'\n" for s in pieces))
    clip=base/(file.stem+'.mov')
    key=base/(file.stem+'.json')
    meta=dict(start=lo,end=hi,hd=hd,source=[m.digest(x) for x in pieces])
    if key.exists() and file.exists():
        received=json.loads(key.read_text())
        assert received==dict(meta,encoded=m.digest(file)),file
        print('Verified cached encoding',file,flush=True)
        return
    filt=(f"noise=drop='lt(n,{lo-start})+gte(n,{hi-start})',"
          "setts=pts=N*1001:dts=N*1001:duration=1001:time_base=1/30000")
    ff(['-f','concat','-safe','0','-i',listing,'-map','0:v','-c:v','copy','-bsf:v',filt,
        '-video_track_timescale','30000','-color_range','tv','-color_primaries','bt709',
        '-color_trc','bt709','-colorspace','bt709','-movflags','+write_colr',clip])
    m.video_checks(clip,hi-lo)
    hashes=[h for p in pieces for h in check.payload_hash(p)]
    assert list(check.payload_hash(clip))==hashes[lo-start:hi-start]
    # The temporary guide is discarded. The entire released film keeps
    # exactly one audio stream, the original AAC with original timestamps.
    assert not file.exists(),('Unverified file',file)
    args=['-i',clip,'-ss',str(lo/fps),'-i',m.AUDIO]
    d.write_video(file,hi-lo,hd,'slow',None,args,True,threads=4 if hd else 9)
    m.write_json(key,dict(meta,encoded=m.digest(file)))
def package(kind,mode,insert):
    hd=kind=='HD'
    render=mode!='copy'
    if insert is not None:assert mode=='prepare'
    old=Path(f'film/28-The-Battle-of-Earth-{kind}.mp4')
    base=Path('build/kinetic')/(kind+('-locked' if render else '-trial'))
    base.mkdir(exist_ok=True)
    out=Path(f'film/29-The-Battle-of-Earth-{kind}.mp4') if render else base/'check.mp4'
    if mode=='finish':assert not out.exists()
    digest=m.digest(old)
    assert f'{digest}  {old}' in Path('reference/threshold/Checksums.sha256').read_text().splitlines()
    header,v=probe(old)
    audio,a=probe(old,'a')
    k=[i for i,p in enumerate(v) if 'K' in p['flags']]
    assert len(v)==N and all(v[i]['pts']==i*1001 and v[i]['dts']==(i-1)*1001 for i in k)
    # Move complete IDR groups as soon as each ProRes reel is sealed.
    # The encoder can run alongside the remaining renders. The last
    # fragment of any open group stays with the following span.
    cuts=[]
    for (l,h),breaks in zip(ranges,((2340,), (5821,5960,6070,6285), ())):
        boundaries=[max(i for i in k if i<=target) for target in (l,*breaks)]
        boundaries.append(min(i for i in k if i>=h))
        cuts.extend(zip(boundaries,boundaries[1:]))
    assert len(cuts)==8 and all(lo<hi for lo,hi in cuts)
    end=0
    files=[]
    expected=[]
    originals=[]
    changed=[]
    for j,(lo,hi) in enumerate([*cuts,(N,N)]):
        assert end<=lo<=hi
        for first,last,fresh in [(end,lo,False),(lo,hi,True)]:
            if last==first:continue
            if mode=='prepare' and (not fresh or insert is not None and j!=insert):continue
            print(kind,'Closed groups',first,last,'rendered' if fresh and render else 'carry',flush=True)
            name=base/f'{first:05}-{last:05}.mp4'
            assert sorted(p['pts'] for p in v[first:last])==list(range(first*1001,last*1001,1001))
            checked=Path('build/kinetic')/(kind+'-trial')/name.name
            if render and not fresh and checked.exists():
                # Packet-for-packet verified in the dry run. Validate again
                # below, comparing payload, metadata, DTS and PTS.
                sp.run(['cp','-c','-p',checked,name],check=True)
            elif not fresh or not render:split(old,name,first,last)
            else:encode_insert(name,first,last,hd,base)
            setup,p=probe(name)
            assert setup==header,(name,setup,header)
            assert len(p)==last-first and 'K' in p[0]['flags'] and p[0]['pts']==0 and p[0]['dts']==-1001,(name,p[0])
            q=shifted(p,first)
            if not fresh or not render:equal(v[first:last],q,name)
            (changed if fresh else originals).extend(q)
            expected.extend(q)
            files.append(name)
        end=hi
    if mode=='prepare':return
    assert len(expected)==N
    listing=base/'video.ffconcat'
    listing.write_text("ffconcat version 1.0\n"+"".join(f"file '{x.name}'\n" for x in files))
    dest=base/'result.mp4'
    ff(['-f','concat','-safe','1','-auto_convert','0','-i',listing,'-i',old,'-map','0:v:0','-map','1:a:0',
        '-map_metadata','-1','-map_chapters','-1','-c','copy',
        '-bsf:v','setts=pts=PTS-DTS+(N-1)*1001:dts=(N-1)*1001:duration=1001:time_base=1/30000',
        '-movie_timescale','240000','-video_track_timescale','30000','-use_editlist','0',
        '-movflags','+negative_cts_offsets+faststart+write_colr','-metadata','title=The Battle of Earth | A Fan Remaster',
        '-metadata','comment='+d.reserve(S),dest])
    d.install_tag(dest,S)
    final,p=probe(dest)
    config,sound=probe(dest,'a')
    assert final==header and config==audio
    equal(expected,p,'video')
    equal(a,sound,'audio')
    check.check_timing(dest,N,False)
    def track(data):
        return hashlib.sha256(json.dumps(data,sort_keys=True).encode()).hexdigest()
    print('All',len(p),'frames accounted for. Matched',len(originals),'outside the new groups and all',len(sound),'audio packets, including timing.',flush=True)
    if render:
        m.write_json(here/('Packets-'+kind+'.json'),dict(reference=m.digest(old),release=m.digest(dest),
            inserts=cuts,replaced_GOP_frames=len(changed),untouched_video=len(originals),
            untouched_audio=len(sound),video_configuration=header,audio_configuration=audio,
            retained_picture_hash=track(originals),insert_picture_hash=track(changed),original_audio_hash=track(sound)))
    dest.replace(out)
    print('Ready',out,flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('kind',choices=['HD','4K'])
    p.add_argument('mode',choices=['copy','prepare','finish'])
    p.add_argument('--insert',type=int,choices=range(8))
    package(**vars(p.parse_args()))

