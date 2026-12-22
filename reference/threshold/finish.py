"""Conform a single corrected practical light effect into the 4K film.

All 259 ProRes frames are keyframes. Retain the approved ProRes packets on
both sides. Compare packet hashes in order after remuxing, then recheck
every delivered frame. This runs from the project root. Holds an independent
render inventory for the revised shader. No writes to any original movie.
"""
import sys,json,os,hashlib,subprocess as sp
from pathlib import Path
import shutil
sys.path.insert(0,'production')
import master as m
if not __debug__:raise RuntimeError("Checks must be enabled")
ref=Path("reference/threshold")
previous=Path("build/project29")
final=Path("build/project30")
work=Path("build/threshold/fillet")
patch=work/'build/rim-full.mov'
original=json.loads((previous/'manifest.json').read_text())
locked=json.loads((final/'manifest.json').read_text())
assert locked['timeline']==original['timeline']
assert locked['parameters']==original['parameters']==m.PARAMS
assert locked['sha256'].keys()==original['sha256'].keys()
diff=[k for k in locked['sha256'] if locked['sha256'][k]!=original['sha256'][k]]
assert diff==['production/shade.metal']
assert m.digest(work/diff[0])==locked['sha256'][diff[0]]
assert m.digest(ref/'manifest.json')==m.digest(previous/'manifest.json')
assert m.digest(ref/'final-manifest.json')==m.digest(final/'manifest.json')
assert 'Active frames [2397, 2478)' in (ref/'rim.txt').read_text()
def packets(path):
    out=sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_packets',
           '-show_entries','packet=data_hash','-show_data_hash','sha256','-of','json',path])
    return [p['data_hash'].split(':')[1] for p in json.loads(out)['packets']]
def remux(src,dest,start=None,end=None):
    cmd=['ffmpeg','-nostdin','-v','error','-xerror','-y']
    split=start is not None
    if not split:cmd+=['-f','concat','-safe','1']
    cmd+=['-i',src,'-map','0:v:0','-c:v','copy']
    filt="noise=drop='lt(n,%d)+gte(n,%d)',"%(start,end) if split else ''
    filt+='setts=pts=N*1001:dts=N*1001:duration=1001:time_base=1/30000'
    sp.run(cmd+['-bsf:v',filt,'-video_track_timescale','30000','-color_range','tv',
            '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
            '-movflags','+write_colr',dest],check=True)
def insert(origin,dest):
    m.video_checks(patch,83)
    old=packets(origin)
    revision=packets(patch)
    assert len(old)==259 and len(revision)==83
    proofs=[old[56]==revision[0],old[138]==revision[82]]
    print("Controls 2396, 2478 identical ProRes frames",proofs,flush=True)
    assert all(proofs), 'Inspect the reference handles before proceeding'
    plan=[('head',origin,0,57,old[:57]),('inlay',patch,1,82,revision[1:-1]),('tail',origin,138,259,old[138:])]
    edit=work/'build/assembly'
    edit.mkdir(exist_ok=True)
    listing=edit/'pieces.ffconcat'
    cuts="ffconcat version 1.0\n"
    final_packets=[]
    for name,path,start,end,digests in plan:
        piece=edit/(name+'.mov')
        remux(path,piece,start,end)
        m.video_checks(piece,end-start)
        assert packets(piece)==digests,name
        final_packets.extend(digests)
        cuts+="file '"+piece.name+"'\n"
    listing.write_text(cuts)
    temp=edit/'finished.mov'
    remux(listing,temp)
    m.video_checks(temp,259)
    assert packets(temp)==final_packets
    changes=[i+2340 for i,(a,b) in enumerate(zip(old,final_packets)) if a!=b]
    assert changes and min(changes)>=2397 and max(changes)<2478
    (ref/'cutter-packets.tsv').write_text('frame\toriginal_sha256\tfinal_sha256\n'+''.join(
        f'{i+2340}\t{a}\t{b}\n' for i,(a,b) in enumerate(zip(old,final_packets))))
    m.write_json(ref/'cutter-conform.json',dict(reference=m.digest(origin),alternate=m.digest(patch),
         final=m.digest(temp),change_count=len(changes),first=min(changes),last=max(changes),
         controls={'2396':old[56],'2478':old[138]},packet_sequence_sha256=m.digest(ref/'cutter-packets.tsv')))
    print("Changed",len(changes),"frames in",min(changes),max(changes),flush=True)
    assert not dest.exists()
    temp.rename(dest)
def conform():
    count=0
    for a,b in m.spans():
        m.ROOT=previous
        src=m.part(a,b)
        if not src.with_suffix('.json').is_file():continue
        m.ROOT=final
        dst=m.part(a,b)
        full='--full' in sys.argv
        if dst.with_suffix('.json').exists() and not full:
            count+=b-a
            continue
        m.ROOT=previous
        m.verify(src,a,b,False)
        m.video_checks(src,b-a)
        m.ROOT=final
        if a==2340:
            if not dst.exists():
                if '--insert' not in sys.argv:
                    if full:raise RuntimeError('Cut not ready')
                    continue
                insert(src,dst)
            metadata=json.loads((ref/'cutter-conform.json').read_text())
            assert m.digest(src)==metadata['reference'] and m.digest(dst)==metadata['final']
            assert m.digest(patch)==metadata['alternate']
        else:
            if not dst.exists():
                partial=dst.with_suffix('.incoming.mov')
                assert not partial.exists()
                try:sp.run(['cp','-c',src,partial],check=True)
                except sp.CalledProcessError:
                    assert not partial.exists()
                    shutil.copy2(src,partial)
                assert m.digest(src)==m.digest(partial)
                partial.rename(dst)
            assert m.digest(dst)==json.loads(src.with_suffix('.json').read_text())['sha256']
        m.verify(dst,a,b,True)
        print('Passed',a,b,dst.name,flush=True)
        count+=b-a
    print("Verified",count,"frames",flush=True)
    if '--full' in sys.argv:assert count==9527
if __name__=='__main__':conform()

