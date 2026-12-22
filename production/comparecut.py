"""Compare delivered exposures with the last complete review in presentation order.

Use python production/comparecut.py <review.mp4> <render_root> <workdir>.
Each call adds only verified, checksum-matching parts. --require-full rejects
partial films. Metric columns refer to a 432px luma reduction in Rec.709.
This flags places to inspect. A different composition is expected when we
deliberately change a camera, so no automatic cuts or timing correction.
"""
from pathlib import Path
import argparse
import csv
import subprocess as sp
import hashlib
import json
import numpy as np
import master as m

W,H=432,180

def pictures(path,count):
    p=sp.Popen(['ffmpeg','-nostdin','-loglevel','error','-xerror','-threads','4','-filter_threads','3',
        '-i',path,'-map','0:v:0','-an','-sn','-vf',f'scale={W}:{H}:flags=area:in_range=tv:out_range=tv,format=yuv420p,extractplanes=y',
        '-fps_mode','passthrough','-f','rawvideo','-'],stdout=sp.PIPE,bufsize=W*H*3)
    try:
        for _ in range(count):
            data=p.stdout.read(W*H)
            if len(data)!=W*H:raise ValueError(f'Missing picture in {path}')
            yield np.frombuffer(data,dtype='u1')
        if p.stdout.read(1) or p.wait()!=0:raise ValueError(f'Unexpected length or corruption in {path}')
    finally:
        if p.poll() is None:
            p.terminate()
            p.wait()

def reference(path,workdir,n):
    ref=workdir/'reference.y'
    meta=ref.with_suffix('.json')
    fingerprint=dict(sha256=m.digest(path),width=W,height=H,count=n)
    if not (ref.exists() and ref.stat().st_size==W*H*n and
            meta.exists() and json.loads(meta.read_text())==fingerprint):
        with ref.open('wb') as fd:
            for image in pictures(path,n):fd.write(image)
        m.write_json(meta,fingerprint)
    return np.memmap(ref,np.uint8,'r',shape=(n,W*H)),fingerprint['sha256']

def run(review,render_root,workdir,require_full):
    workdir.mkdir(parents=True,exist_ok=True)
    m.ROOT=render_root
    manifest=render_root/'manifest.json'
    version=json.loads(manifest.read_text())
    if version['parameters']!=m.PARAMS:raise ValueError('Unexpected frame plan')
    n=m.SPANS[-1]
    ref,checksum=reference(review,workdir,n)
    previous=None
    rows=[]
    for start,end in m.spans():
        part=m.part(start,end)
        side=part.with_suffix('.json')
        if not side.exists():break
        info=json.loads(side.read_text())
        if (info['start'],info['end'],info['manifest'])!=(start,end,m.digest(manifest)):
            raise ValueError(('Wrong source',side))
        state=workdir/f'{start:05d}-{end:05d}.npz'
        identity=checksum+info['sha256']+str(W)+str(H)
        if state.exists():
            with np.load(state) as last:
                if last['fingerprint'].item()==identity:
                    rows.extend(last['data'])
                    previous=last['tail']
                    continue
        m.verify(part,start,end,False)
        chunk=[]
        for f,y in enumerate(pictures(part,end-start),start):
            delta=np.mean(np.abs(y.astype(np.int16)-previous)) if previous is not None else 0.
            idx=np.arange(max(0,f-2),min(n,f+3))
            d=np.mean(np.abs(ref[idx].astype(np.int16)-y),axis=1)
            best=np.argmin(d)
            e0=d[f-idx[0]]
            chunk.append((f,y.mean(),y.max(),delta,e0,idx[best]-f,e0-d[best]))
            previous=y
        np.savez(state,data=np.array(chunk),tail=previous,fingerprint=identity)
        print('Decoded verified frames',start,'to',end-1,flush=True)
        rows.extend(chunk)
    if not rows:raise ValueError('No completed spans')
    grid=np.asarray(rows)
    f=grid[:,0].astype(int)
    print(len(f),'exposures. Mean error vs review %.3f codes, median %.3f'%(grid[:,4].mean(),np.median(grid[:,4])))
    with (workdir/'comparison.csv').open('w') as out:
        writer=csv.writer(out)
        writer.writerow(['frame','mean','peak','change','error_review','best_offset','improvement'])
        writer.writerows((int(k),round(v,3),int(b),round(d,4),round(e,4),int(offset),round(gain,4))
                         for k,v,b,d,e,offset,gain in rows)
    def groups(arr):
        if not len(arr):return []
        return [(int(a[0]),int(a[-1])) for a in np.split(arr,1+np.flatnonzero(np.diff(arr)>1))]
    for name,test in [('Dark',grid[:,2]<23),('Identical pairs',(grid[:,3]==0)&(f>0)),
                      ('Visibly different vs review',grid[:,4]>8),
                      ('Closer match to a neighbour',grid[:,6]>.5)]:
        g=groups(f[test])
        print(name,len(g),'groups',g[:18])
    print('Largest exposure changes',[(int(i),round(float(grid[i,3]),1)) for i in np.argsort(-grid[:,3])[:12]])
    if not np.array_equal(f,np.arange(len(grid))) or (require_full and len(grid)!=n):
        raise SystemExit('Incomplete or out-of-order delivery')
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('review',type=Path)
    ap.add_argument('render_root',type=Path)
    ap.add_argument('workdir',type=Path)
    ap.add_argument('--require-full',action='store_true')
    run(**vars(ap.parse_args()))

