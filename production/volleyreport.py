"""Validate the camera move, launches and impacts between two volleycheck runs.

Usage: .venv/bin/python production/volleyreport.py OLD NEW
For a camera-only change, include --same-action. With --refit the direction,
muzzle and release must agree. Physical contact with a refitted shield may
occur at a different depth, so the report includes each such adjustment.
"""
from pathlib import Path
from argparse import ArgumentParser
import numpy as np
import hashlib

def frames(file):
    x=np.fromfile(file,'<i4')
    y=x.view('<f4')
    i=0
    while i<len(x):
        f,t=int(x[i]),float(y[i+1])
        i+=2
        start=i
        while x[i]!=-97:i+=15
        actors=x[start:i].reshape(-1,15)
        i+=1
        paths={}
        while x[i]!=-98:
            key=tuple(map(int,x[i:i+4]))
            paths.setdefault(key,[]).append(y[i+4:i+13].reshape(3,3))
            i+=13
        i+=1
        yield f,t,actors,paths

def check(old,new,same_action,refit):
    source=old/'staging.bin'
    result=new/'staging.bin'
    for p in (source,result):
        print(p,hashlib.sha256(p.read_bytes()).hexdigest())
    if same_action:assert source.read_bytes()==result.read_bytes()
    prev,curr=[np.loadtxt(p/'camera.csv',delimiter=',',skiprows=1) for p in (old,new)]
    assert prev.shape==curr.shape and np.array_equal(prev[:,:3],curr[:,:3])
    if refit:assert np.array_equal(prev[:,:16],curr[:,:16])
    for label,c in (('Previous',prev),('Current',curr)):
        both=np.all((c[:,11:15]>.02)&(c[:,11:15]<.98),axis=1)
        peak=c[(c[:,0]>=5375)&(c[:,0]<=5415),15:18]
        print(label,'both subjects in frame %.3f s, frames 5375–5415 mean projected Fleet centres, MACs and Archers'%(np.sum(both)*1001/30000),np.round(np.mean(peak,axis=0),2))
    changes={}
    first=[{},{}]
    mx=0.
    views=placements=physical=0
    for before,after in zip(frames(source),frames(result),strict=True):
        f,t,a,x=before
        g,u,b,y=after
        assert f==g and t==u
        assert np.array_equal(a[:,:3],b[:,:3])
        # The missile's guide point responds to the actual field. Every
        # other transform (including every crewed vehicle) must be identical.
        hulls=a[:,2]!=25
        assert np.array_equal(a[hulls],b[hulls]),f
        if (~hulls).any():
            d=a[~hulls,3:6].view('<f4')-b[~hulls,3:6].view('<f4')
            mx=max(mx,float(np.max(np.linalg.norm(d,axis=1))))
        for i,shots in enumerate([x,y]):
            for key,paths in shots.items():
                if key[3]>0:first[i].setdefault(key,f)
        for k in set(x)|set(y):
            l,r=x.get(k,[]),y.get(k,[])
            if len(l)!=len(r):print('Difference in active heads at',f,k,len(l),len(r))
            for left,right in zip(l,r):
                if np.array_equal(left,right):continue
                delta=np.linalg.norm(left-right,axis=1)
                assert delta[0]==0 and delta[2]<.01,(f,k,delta)
                changes.setdefault(k,[]).append([f,*delta])
        views+=1
        placements+=len(a)
        physical+=int(hulls.sum())
    assert first[0]==first[1]
    assert mx<.01 and views==588
    print(f'{views} centre exposures. All {placements} model identities, {physical} non-missile placements and {len(first[0])} tagged first exposures match.')
    print('Maximum shift in a missile centre, metres',mx)
    for k in sorted(changes):
        values=np.asarray(changes[k])
        print(k,'max delta in metres at muzzle, contact, in flight',np.round(values[:,1:].max(0),6))
if __name__=='__main__':
    parser=ArgumentParser(description=__doc__)
    parser.add_argument('old',type=Path)
    parser.add_argument('new',type=Path)
    parser.add_argument('--same-action',action='store_true')
    parser.add_argument('--refit',action='store_true')
    check(**vars(parser.parse_args()))

