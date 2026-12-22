"""Compare the actual inputs to the camera, objects and lights on two cuts.
Both comparison binaries must be compiled against their own production trees.
"""
import struct,sys,subprocess as sp
from pathlib import Path
from collections import Counter
import numpy as np
p=Path('build/kinetic')
start,end,density=map(int,sys.argv[1:4])
assert 0<=start<end<=9527 and 1<=density<=96
workers=[sp.Popen([p/f'scope{n}',str(start),str(end),str(density)],stdout=sp.PIPE) for n in (28,29)]
def frame(stream,f,k):
    h=stream.read(28)
    i,j,plate,reel,n,m,o=struct.unpack('=7i',h)
    assert (i,j)==(f,k)
    assert 0<=max(n,m,o)<500000
    blocks=[h[8:16]]
    for size in [20,60,62*n,8*m,16*o]:
        x=stream.read(4*size)
        assert len(x)==4*size
        blocks.append(x)
    return blocks
def diffs(a,b,desc):
    if a==b:return 0.,-1
    if len(a)!=len(b):return -1.,-2
    va,vb=(np.frombuffer(x,np.float32) for x in [a,b])
    if desc=='objects':
        # Each object has 28 float fields, 32 16-bit hatch positions
        # and four vectors of shield windows. Packed hatch positions
        # can have the same bits as NaNs when interpreted as floats.
        ta,tb=(u.reshape(-1,62) for u in (va,vb))
        d=np.empty_like(ta)
        d[:,:30]=np.abs(ta[:,:30]-tb[:,:30])
        d[:,46:]=np.abs(ta[:,46:]-tb[:,46:])
        d[:,30:46]=ta[:,30:46].view(np.uint32)!=tb[:,30:46].view(np.uint32)
        d=d.ravel()
    else:d=np.abs(va-vb)
    if not np.isfinite(d).all():raise ValueError(('non-finite data',f,k,desc))
    n=np.argmax(d)
    return float(d[n]),n
out=Path('reference/kinetic')/f'scope-{start}-{end}-{density}.tsv'
regions=Counter()
outside=Counter()
big={}
names=['plate','camera','light','objects','lamps','effects']
with out.open('w') as log:
    print('frame','stratum','group','peak','index','mesh','old','new',sep='\t',file=log)
    for f in range(start,end):
        for k in range(density):
            a,b=[frame(w.stdout,f,k) for w in workers]
            for desc,x,y in zip(names,a,b):
                d,i=diffs(x,y,desc)
                if d==0:continue
                mesh=-1
                if desc=='objects' and i>=0:mesh=int(np.frombuffer(x,np.float32)[(i//62)*62])//3
                old,new=[np.frombuffer(t,np.float32)[i] if i>=0 else len(t) for t in [x,y]]
                if desc=='objects' and i>=0 and 30<=i%62<46:
                    old,new=[np.frombuffer(t,np.uint16)[i*2:i*2+2].tolist() for t in (x,y)]
                print(f,k,desc,'%.9g'%d,i,mesh,old,new,sep='\t',file=log)
                regions[desc]+=1
                if not (1729<=f<2599 or 5549<=f<6463 or 8053<=f<8183):
                    outside[desc]+=1
                    if d<0 or d>big.get(desc,(0,))[0]:big[desc]=(d,f,k,i,mesh)
        if (f+1)%500==0:
            print(f+1,flush=True)
            log.flush()
for proc in workers:
    assert not proc.stdout.read(1)
    assert not proc.wait()
print('Compared',end-start,'frames at',density,'shutter samples')
print('Differing strata',regions)
print('Outside the render windows',outside,big)

