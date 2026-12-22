"""Report sealed spans separately from rendered packets on disk.
Run from the project root. The encoder buffers the most recent frames.
"""
import json,re,struct,time
from pathlib import Path
from conform import ranges,m,final,replace
m.ROOT=final
checked=ready=0
target=sum(y-x for x,y in ranges)
for lo,hi in m.spans():
    part=m.part(lo,hi)
    if part.exists() and part.with_suffix('.json').exists():
        checked+=hi-lo
        if replace(lo,hi):ready+=hi-lo
progress=ready
print(ready,'of',target,'frames sealed in the planned replacement windows.')
for p in sorted(final.glob('*.partial.mov')):
    start,stop=map(int,p.name.split('.')[0].split('-'))
    size=p.stat().st_size
    n=0
    with p.open('rb') as f:
        header=f.read(36)
        if header[32:]!=b'mdat':continue
        while f.tell()+8<=size:
            count,icpf=struct.unpack('>I4s',f.read(8))
            if icpf!=b'icpf' or count<10 or f.tell()+count-8>size:break
            f.seek(count-8,1)
            n+=1
    log=Path('build/kinetic/brace/build')/(p.name+'.log')
    entries=re.findall(r'frame (\d+) / \d+\s+([\d.]+)s',log.read_text())
    print(p.stem,n,'of',stop-start,'packets on disk, last written',round(time.time()-p.stat().st_mtime),'s ago')
    if entries:
        done=int(entries[-1][0])+1-start
        progress+=max(done,n)
        print('most recent samples',entries[-3:])
print(f'{progress} of {target} planned frames accounted for. {progress/target:.1%} done. {(target-progress)*1001/30000:.1f} seconds of picture left.')

