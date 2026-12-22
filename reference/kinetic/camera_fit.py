"""Solve a deck-mounted lens against marks taken on the supplied 03 shot.
Coordinates in 466 wide gate. Allow departure once the sill clears the frame."""
import numpy as np,sys
from scipy.optimize import least_squares
from scipy.sparse import lil_matrix
from pathlib import Path
root=Path('build/kinetic')
which=sys.argv[1] if len(sys.argv)>1 else 'Yb'
a=np.loadtxt(root/f'marks{which}.txt',delimiter=',')
# source, hull x,y,w, pillar x,y(top),y(foot),w, visor x,y, edge of deck y, bank
marks=np.array([
[2556,15,27,433,328,43,102,95,332,39,95,-.7],
[2560,36,46,403,328,48,108,98,333,42,96,-.5],
[2564,55,62,369,332,52,114,101,332,47,98,.3],
[2568,72,78,329,342,55,118,104,339,50,99,1.2],
[2572,86,95,301,358,56,124,112,348,53,102,2.1],
[2576,103,116,274,351,57,129,118,338,59,103,3.6],
[2580,115,131,262,349,55,133,121,330,66,107,4.7],
[2586,143,140,214,363,49,136,137,346,67,116,6.2],
[2590,151,134,206,375,36,136,154,334,47,120,7.4],
[2594,151,139,194,398,29,149,178,312,41,126,8.0],
[2598,165,141,182,411,24,163,194,252,48,126,8.4],
[2602,184,140,174,433,27,174,207,173,68,122,8.6],
[2606,192,112,155,459,44,162,256,177,80,115,7.8],
[2610,215,98,126,511,54,195,310,201,70,107,5.4],
[2614,228,108,101,575,73,251,384,234,86,126,3.4],
[2618,237,101,86,0,0,0,0,245,75,137,1.4],
[2622,245,97,74,0,0,0,0,247,77,145,0],
[2626,248,87,62,0,0,0,0,254,73,143,-1.2],
[2630,252,78,51,0,0,0,0,257,67,140,-2.6],
],float)
frames=marks[:,0].astype(int)
b=a[frames-2320,1:]
beg=a[2341-2320:,1:]
P=b[:,:3]
xyz=b[:,3:12].reshape(-1,3,3)
# sample the solid silhouette away from the spines
sx=np.array([-2.11,-2.062,-1.867,-1.569,-1.247,-.936,-.33,.33,.936,1.247,1.569,1.867,2.062,2.11])
sw=np.array([0,.382,.722,.983,1.101,1.136,1.113,1.113,1.136,1.101,.983,.722,.382,0])
sh=np.array([0,.222,.441,.6,.659,.669,.671,.671,.669,.659,.6,.441,.222,0])
contour=np.array([[x,h*np.cos(theta),w*np.sin(theta)] for x,h,w in zip(sx,sh,sw) for theta in np.arange(12)*2*np.pi/12])
outline=np.einsum("kj,ijn->ikn",contour,xyz)+P[:,None,:]
J=12
verts=np.concatenate([b[:,:3,None].transpose(0,2,1),b[:,12:36].reshape(-1,8,3),np.broadcast_to(np.array([[-3.594,1.975,-3.38],[-3.594,0,-3.38],[-4.777,1.975,-3.38],[-2.411,1.975,-3.38],[0,0,.15]]),(len(P),5,3)),outline],axis=1)
def projection(k):
    E=k[:,:3]
    Y,T,R,F=np.radians(k[:,3:]).T
    sy,cy,st,ct,sr,cr=np.sin(Y),np.cos(Y),np.sin(T),np.cos(T),np.sin(R)[:,None],np.cos(R)[:,None]
    d=np.stack([sy*ct,st,cy*ct],axis=-1);x=np.stack([-cy,np.zeros_like(cy),sy],axis=-1)
    y=np.cross(x,d)
    right=x*cr-y*sr;up=y*cr+x*sr
    rel=verts-E[:,None,:]
    a=np.einsum("ijk,ilk->ijl",rel,np.stack([right,-up,d],axis=1))
    p=a[:,:,:2]/np.maximum(a[:,:,2:3],.325)*(233/np.tan(F/2))[:,None,None]+[233,97.56]
    outline=p[:,14:];hi=outline.max(axis=1);lo=outline.min(axis=1)
    w=hi-lo;middle=(hi+lo)/2
    h=p[:,1];pillar=p[:,9];bottom=p[:,10]
    return np.c_[frames,middle,w[:,0],pillar[:,0],pillar[:,1],bottom[:,1],p[:,11,0]-p[:,12,0],h,p[:,13,1],k[:,5]]
# A single smoothly moving lens across all the marks. Prefer a gradual
# zoom and a low track. Use a softer weight for objects clipped by the frame.
n=len(P)
sig=np.ones_like(marks)*[1.,8.,6.,8.,12.,8.,8.,13.,11.,9.,10.,1.4]
sig[frames<2576,1]=36
sig[frames<2576,2]=19
sig[frames<2576,3]=60
sig[frames>=2601,8:10]*=1.31
sig[(frames>=2595)&(frames<=2607),3]*=.84
sig[frames>=2600,10]*=1.4
sig[frames>=2606,4:8]*=3.5
sig[frames>=2614,4:8]=1e5
sig[frames>=2588,4:8]*=1.37
sig[frames>=2618,8:10]=1e5
sig[frames>=2622,3]=22
dt=np.diff(frames)[:,None]
seed=np.c_[np.interp(frames,[2556,2580,2605,2630],[-.84,-1.23,-1.7,-1.58]),
 np.interp(frames,[2556,2580,2630],[.59,.88,1.02]),np.interp(frames,[2556,2580,2605,2630],[-12.44,-10.77,-7.86,-6.73]),
 np.interp(frames,[2556,2580,2605,2630],[1,5,19,24]),np.interp(frames,[2556,2580,2630],[5,2,1]),marks[:,-1],np.interp(frames,[2556,2580,2630],[72,66,64])]
def err(x):
 k=x.reshape(n,7)
 proj=projection(k)
 rate=np.diff(k,axis=0)/dt
 acc=np.diff(rate,axis=0)/(dt[:-1]+dt[1:]) * 2
 jerk=np.diff(acc,axis=0)*3/(dt[:-2]+dt[1:-1]+dt[2:])
 return np.r_[((proj-marks)/sig).flatten(),((k-seed)/[1.8,.71,2.35,22,9,5,17]).ravel(),(rate/[.106,.07,.225,1.21,.65,.51,.59]).ravel(),
            (acc/[.009,.005,.014,.105,.097,.052,.059]).ravel(),(jerk/[.0021,.0013,.0026,.022,.019,.013,.0093]).ravel()]
pattern=lil_matrix((len(err(seed)),7*n));j=0
for w,m in [(1,12),(1,7),(2,7),(3,7),(4,7)]:
 for i in range(n+1-w):
  pattern[j:j+m,7*i:7*(i+w)]=1;j+=m
ls=least_squares(err,seed.ravel(),bounds=(np.tile([-3.4,.24,-12.89,-15,-15,-10,39],n),np.tile([1.1,2.7,-3.9,62,17,16,103],n)),jac_sparsity=pattern.tocsr(),x_scale="jac",max_nfev=140,ftol=2e-6)
k=ls.x.reshape(n,7)
sol=projection(k)
print(round(ls.cost,1),ls.nfev)
for f,t,z in zip(frames,k,sol):
 print('%d %5.2f %4.2f %6.2f %4.1f %5.1f %4.1f %4.1f'%(f,*t),' |',' '.join(str(int(x)) for x in z[1:7]),int(z[8]),int(z[9]),int(z[10]))
np.savetxt(root/f'solve{which}.csv',np.c_[frames,k,sol[:,1:]],fmt='%.6f',delimiter=',')

