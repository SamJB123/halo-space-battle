"""Check for changes of mesh density in a visible, tracked object.

Run production/kinematics.cpp with no arguments first. Plane tests are
deliberately conservative and include occluded objects for inspection.
"""
from pathlib import Path
import numpy as np
import sys
path=Path('build/actors.f32')
data=np.memmap(path,np.float32,mode='r').reshape(-1,23)
actors=data[(data[:,3]>=0)&((data[:,3]<200)|(data[:,3]>=300))]
actors=actors[np.lexsort((actors[:,0],actors[:,3]))]
order=(actors[1:,0]-actors[:-1,0]==1)&(actors[1:,3]==actors[:-1,3])
def changes(test):
    x=actors[:-1, :][test&order]
    y=actors[1:, :][test&order]
    return x,y
old,new=changes(actors[1:,22]!=actors[:-1,22])
visible=(old[:,21]+new[:,21])>0
present=(old[:,21]*new[:,21])>0
px=np.minimum(3840,np.abs(np.maximum(old[:,20],new[:,20]))*3840)
v=visible&(px>34)
print(f'{len(actors)} poses. Mesh changes {len(old)}, in frustum {np.sum(visible)}, both {np.sum(present)}, over 34 px {np.sum(v)}')
print(' frame  cut  slot model  LOD     x     y   size both')
for j in np.argsort(-px*visible):
    if not visible[j]:continue
    a,b=old[j],new[j]
    print('%6d %3d %5d %4d   %d>%d %5.2f %5.2f %6.0f   %d'%(b[0],b[2],b[3],b[4],a[22],b[22],b[17],b[18],px[j],present[j]))

if '--strict' in sys.argv and (visible.any() or not len(actors)):
    sys.exit('Inspect visible mesh transitions or empty input')

