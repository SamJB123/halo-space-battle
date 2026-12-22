"""Carry only verified, unchanged ProRes ranges to the revised master.

The shutter survey runs against the archived and the revised scene. Check
camera, placement, effects, angular velocity, aperture, lamp state and the
actual triangles for every mesh referenced at any of the 96 shutter samples.
Read and verify every source checksum and packet header before trusting a copy.
"""
import json,shutil,subprocess as sp,sys
from pathlib import Path
sys.path.insert(0,'production')
import master as m
old,new=map(Path,['build/project28','build/project29'])
work,ref=map(Path,['build/threshold','reference/threshold'])
previous=json.loads((old/'manifest.json').read_text())
current=json.loads((new/'manifest.json').read_text())
assert current['parameters']==previous['parameters']==m.PARAMS
assert current['timeline']==previous['timeline']==(ref/'timeline.tsv').read_text()
assert m.digest(old/'manifest.json')==m.digest('reference/master/manifest.json')
assert m.digest(new/'manifest.json')==m.digest(ref/'manifest.json')
assert m.digest(work/'render28')==previous['sha256']['build/render']
for file,checksum in previous['sha256'].items():
    if file.startswith('production/'):
        assert m.digest(work/'base'/file)==checksum
    elif file!='build/render':
        assert current['sha256'][file]==checksum,file
def survey(path):
    return {(s[0],int(s[1])):s for s in map(str.split,path.read_text().splitlines())}
before=survey(ref/'exposures28.txt')
after=survey(ref/'exposures29.txt')
candidates=survey(ref/'candidates29.txt')
expected=[(a,b) for a,b in m.spans() if b<=1729 or a>=3460 and b<=5260]
assert all(k in before and before[k]==v for k,v in after.items())
assert [k[1] for k in after if k[0]=='span']==[a for a,_ in expected]
assert all(k in candidates and candidates[k]==v for k,v in after.items())
for a in [3068,5260]:
    assert before['span',a]!=candidates['span',a]
changes={name for name,d in current['sha256'].items() if previous['sha256'].get(name)!=d}
print('Changed files:',', '.join(sorted(changes)))
print('The rejected earlier intervals at 3068 and 5260 contain old Ticks and the old pressure bay respectively.')
assert current['stat']==m.manifest()
m.ROOT=new
assert m.seal()==current['stat']
saved={}
for a,b in expected:
    data=after['span',a]
    assert int(data[2])==b and int(data[3])==(b-a)*(1 if a in [0,531] else 96)
    assert list(map(int,data[4:7]))==[0,0,0]
    for mesh in data[9:]:
        key=('geometry',int(mesh))
        assert before[key]==after[key]
    m.ROOT=old
    origin=m.part(a,b)
    m.verify(origin,a,b,False)
    m.video_checks(origin,b-a)
    m.ROOT=new
    dest=m.part(a,b)
    if not dest.exists():
        partial=dest.with_suffix('.carry.mov')
        assert not partial.exists()
        try:sp.run(['cp','-c',origin,partial],check=True)
        except sp.CalledProcessError:
            assert not partial.exists()
            shutil.copy2(origin,partial)
        assert m.digest(partial)==m.digest(origin)
        partial.rename(dest)
    m.verify(dest,a,b,True)
    source=json.loads(origin.with_suffix('.json').read_text())
    existing=json.loads(dest.with_suffix('.json').read_text())
    assert source['sha256']==existing['sha256']
    saved[dest.name]=dict(frames=b-a,sha256=existing['sha256'],exposures=data[8],samples=int(data[3]),meshes=len(data[9:]))
    print('Verified and carried',a,'to',b-1,data[8][:20],flush=True)
assert current['stat']==m.manifest()
m.write_json(ref/'inherited.json',dict(previous=m.digest(old/'manifest.json'),revision=m.digest(new/'manifest.json'),
     before=m.digest(ref/'exposures28.txt'),after=m.digest(ref/'exposures29.txt'),frames=sum(v['frames'] for v in saved.values()),ranges=saved))
print('Verified',sum(v['frames'] for v in saved.values()),'pictures.')

