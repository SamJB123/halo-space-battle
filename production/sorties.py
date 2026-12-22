import numpy as np
from scipy.spatial import cKDTree
import collections
a=np.fromfile('build/actors.f32',np.float32).reshape(-1,23)
a=a[a[:,3]>=1000]
pairs={}
for z in np.split(a,np.where(np.diff(a[:,0])!=0)[0]+1):
 b=z[:,5:8]
 ix=cKDTree(b).query_pairs(92,output_type='ndarray')
 if not len(ix):continue
 d=b[ix[:,1]]-b[ix[:,0]]
 n=np.linalg.norm(d,axis=1)
 key=(z[:,3]-1000).astype(int)
 sizes=np.array([[33,15,18] if k==6 else [34,8,37] if k==5 else [18,6,13] for k in z[:,4]])
 r=np.zeros(len(d))
 for i in ix.T:
    r+=np.linalg.norm((np.einsum("kij,kj->ki",z[i,8:17].reshape(-1,3,3),d)/n[:,None])*sizes[i],axis=1)
 for j in np.where(r>n)[0]:
    x,y=ix[j]
    p=tuple(sorted((key[x],key[y])))
    if p not in pairs or n[j]<pairs[p][0]:pairs[p]=(n[j],z[x,1],max(0,*[z[u,21]*z[u,20]*1440 for u in [x,y]]))
by=collections.Counter()
with open('build/danger.csv','w') as f:
 for k,(p,t,r) in pairs.items():
    by[(int(t),bool(r>6))]+=1
    print('%d,%d,%.1f,%.3f,%d'%(*k,p,t,int(r)),file=f)
print(len(pairs),sorted(by.items()))
for k,(p,t,r) in sorted(pairs.items(),key=lambda h:-h[1][2])[:10]:print('%d %d %.1fm %.3f %dpx'%(*k,p,t,int(r)))
