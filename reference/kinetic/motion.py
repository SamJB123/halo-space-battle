"""Summarise the rendered key action in deck and flight coordinates."""
from pathlib import Path
import numpy as np
here=Path(__file__).parent
def read(file):
    return np.genfromtxt(file,names=True,delimiter=',').view(np.recarray)
def vector(a,*columns):
    return np.stack([a[k] for k in columns],axis=1)
def rate(p):
    return np.linalg.norm(np.diff(p,axis=0,prepend=p[:1]),axis=1)*30000/1001
def flight(a):
    a=a[a.f%1==0]
    f=a.f
    p=vector(a,'x','y','z')
    v=rate(p)
    sel=(f>=2070)&(f<2393)
    j=np.argmax(np.diff(v[sel]))
    print('Flight between frames 2070 and 2392. Largest speed increase in one frame %.4f m/s at %d'%(np.diff(v[sel])[j],f[sel][j+1]))
    angles=np.rad2deg(np.unwrap(np.deg2rad(vector(a,'yaw','pitch','bank')),axis=0))
    turn=np.linalg.norm(np.diff(angles,n=2,axis=0),axis=1)
    peaks=[]
    for lo,hi in [(2169,2267),(2342,2391)]:
        peak=turn[(f[2:]>=lo)&(f[2:]<=hi)].max()
        print('Peak change in turn over frames %d to %d was %.4f degrees/frame²'%(lo,hi,peak))
        peaks.append(peak)
    return np.array([np.diff(v[sel])[j],*peaks])
print('Edition 28')
baseline=flight(read(here/'boarding/Flight28.csv'))
print('Edition 29')
new=flight(read(here/'take/Flight.csv'))
assert new[0]<=0 and np.all(new[1:]<.21*baseline[1:])
a=read(here/'take/Anatomy.csv')
a=a[a.f%1==0]
v=rate(vector(a,'bombx','bomby','bombz'))
for tag in ('bomb','head','hip'):
    print(tag,'first whole frame beyond the opening',a.f[a[tag+'z']>0][0])
for f in (6003,6014,6015,6040,6069,6078,6081,6098,6122,6142,6182):
    i=np.flatnonzero(a.f==f)[0]
    print('Frame %4d, charge speed %6.3f m/s, height %.3f m, rail axis %+7.3f m'%(f,v[i],a.bomby[i],a.bombz[i]))
print('Smallest one-frame change in charge speed, running launch through the second grip',np.diff(v[(a.f>=6015)&(a.f<=6122)]).min())
l=read(here/'take/Lens.csv')
c=l[l.f>=5821]
print('Closest surface along the 26 sampled directions',c.clearance.min(),'m at',c.f[c.clearance.argmin()])
print('Peak rate',c.rate.max(),'degrees/frame at',c.f[c.rate.argmax()])
print('Helmet sightline interruptions after reveal',len(c[(c.f>=5898)&(c.shelter!=0)]))
assert c.clearance.min()>.35 and not np.any(c.shelter[c.f>=5898])

