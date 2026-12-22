"""Look for isolated jumps in the assembled film, independently of framing.

Run the current kinematics.cpp first. Work in the common orbital reference
frame, ignoring camera, planet and any unnumbered extra. The two registers per
wreck follow the component pieces after separation. A film cut is never a
reason to drop a pair. Read together with tracecheck and throughcheck, which
sample underlying paths while the exterior is hidden.
"""
import argparse
from collections import Counter
from pathlib import Path
import numpy as np

def inspect(file,strict):
    raw=np.memmap(file,np.float32,'r').reshape(-1,23)
    subjects=(raw[:,3]>=0)&((raw[:,3]<200)|(raw[:,3]>=300))
    a=raw[subjects]
    a=a[np.lexsort((a[:,0],a[:,3]))].astype(np.float64)
    if not a.size or not np.isfinite(a).all():
        raise ValueError('Empty or non-finite trajectory data')
    frame=a[:,0].astype(int)
    key=a[:,3].astype(int)
    delta=np.diff(frame)
    same=np.diff(key)==0
    if np.any(same&(delta==0)):
        raise ValueError('A physical ID was used twice on a frame')
    valid=same&(delta==1)
    window=valid[:-2]&valid[1:-1]&valid[2:]
    print(f'{len(a):,} poses. {len(np.unique(key))} IDs. {valid.sum():,} consecutive pairs, including {np.sum(valid&(np.diff(a[:,2])!=0)):,} across timeline boundaries.')
    issues=0
    # The coda is a later time and a different map. This is the only
    # transition between two coordinate systems after orbital rebasing.
    def event(f,k):
        if (f,k)==(8490,76):return 'Earth map, later'
        if 2380<=f<=2497 and 1000<=k<=1017:return 'boarding collar recoil'
        if (f,k)==(8180,104):return 'helmet brace for landing'
        if f==9095 and 1880<=k<=1890:return 'Scarab recoil'
        if 9130<=f<=9133 and k in (1825,1827,1844,1845):return 'lead dropship breakup'
        if (f,k) in ((9236,1825),(9211,1842)):return 'ground impact'
        if f==9323 and k in (1821,1846,1848,1849):return 'barrier impact'
        return 'inspect'
    def check(v,threshold,units):
        nonlocal issues
        d=np.linalg.norm(v,axis=1)
        residual=np.linalg.norm(v[1:-1]-.5*(v[:-2]+v[2:]),axis=1)
        # Accept acceleration over multiple samples. Flag a one-frame
        # displacement substantially larger than normal travel on both sides.
        jump=d[1:-1]>1.67*.5*(d[:-2]+d[2:])
        ix=1+np.flatnonzero(window&jump&(residual>threshold))
        print(f'Isolated changes, threshold {threshold:g} {units}.')
        grouped={}
        for i in ix:
            f,k=int(frame[i+1]),int(key[i])
            label=event(f,k)
            if label=='inspect' or ((f,k)!=(8490,76) and d[i]>(1.0 if units=='m' else 10.0)):
                issues+=1
                label='inspect'
            grouped.setdefault((f,label),[]).append(i)
        for (f,label),idx in sorted(grouped.items()):
            print(f'{f:5}  {f*1001/30000:7.3f} s   {len(idx):3d} IDs   {d[idx].min():10.3f}–{d[idx].max():10.3f} {units}   {label}   '+','.join(map(str,key[idx])))
    check(np.diff(a[:,5:8],axis=0),.05,'m')
    axes=a[:,8:17].reshape(-1,3,3)
    axes/=np.linalg.norm(axes,axis=2,keepdims=True).clip(.001)
    # Chord of three unit axes scaled to angular displacement for small angles.
    check(np.diff(axes,axis=0).reshape(-1,9)*(180/(np.pi*np.sqrt(2))),1.,'deg-equivalent')
    gaps=Counter((int(frame[i]),int(frame[i+1])) for i in np.flatnonzero(same&(delta>1)))
    print('Last and next exposure by ID group, including off-camera poses')
    for span,n in sorted(gaps.items()):
        note={(530,1729):'supplied opening', (2598,2728):'inside Malta',
              (2727,5778):'different charges, same prop slot',
              (7291,7802):'inside Day of Jubilation',
              (7801,7939):'Chief obscured in the wreck'}.get(span)
        print(span,n,note or 'inspect')
        if note is None:issues+=n
    print(f'{issues} unclassified changes or gaps')
    # No simulated poses in source plates 0–447 and 531–1728.
    # The end title has a virtual camera but no physical subjects.
    camera=raw[raw[:,3]==-1,0]
    complete=np.array_equal(camera,np.r_[448:531,1729:9527])
    complete &= np.array_equal(np.unique(frame),np.r_[448:531,1729:9330])
    print('Full simulated frame coverage:',complete)
    if strict and (issues or not complete):
        raise SystemExit('Review unexplained changes or incomplete coverage')
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('file',type=Path,default=Path('build/actors.f32'),nargs='?')
    ap.add_argument('--strict',action='store_true')
    args=ap.parse_args()
    inspect(args.file,args.strict)

