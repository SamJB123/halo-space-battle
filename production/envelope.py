"""Bake a signed distance volume for the field and shell contacts.
The wattage, structure and timing of the field itself live in the shader.
"""
import numpy as np
from pathlib import Path
from scipy.ndimage import distance_transform_edt, gaussian_filter, binary_fill_holes, label
def bake(which):
    path=Path("build")/which
    with path.with_suffix(".vox").open('rb') as f:
        header=f.read(32)
        dims=np.frombuffer(header,dtype="<i4",count=3)
        x,y,z,dx,offset=np.frombuffer(header,dtype="<f4",offset=12)
        samples=np.fromfile(f,dtype=np.uint8).reshape(*dims[::-1]).astype(bool)
    dist=distance_transform_edt(~samples)
    # Seal narrow joints between plates without filling the neck of a Ket
    # or the spaces beneath a carrier's projecting flight decks.
    inside=binary_fill_holes(dist<=offset/dx)
    cc,count=label(inside)
    if count>1:
        sizes=np.bincount(cc.ravel())[1:]
        inside=cc==np.argmax(sizes)+1
        print(which,'components',sorted(sizes,reverse=True)[:10],flush=True)
    del cc
    field=dist-offset/dx
    field[inside]=np.minimum(field[inside],.5-distance_transform_edt(inside)[inside])
    field=gaussian_filter(field,1.06).astype('f')
    # The isosurface is offset past the furthest protrusion, including
    # aerials and weapon blisters. Check at every voxel carrying geometry.
    field-=max(float(field[samples].max())+1.3,0)
    field*=dx
    print(which,'clearance sample (m)',np.round(np.percentile(-field[samples],[0,5,25,75,99]),2),flush=True)
    with path.with_suffix(".sdf").open("wb") as f:
        f.write(header)
        field.tofile(f)
if __name__=="__main__":
    import argparse
    names=('ket','syfon','seraph')
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('hull',choices=('all',*names),nargs='?',default='all')
    args=p.parse_args()
    for name in (names if args.hull=='all' else (args.hull,)):bake(name)

