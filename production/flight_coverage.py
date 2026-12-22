import collections, numpy as np,sys
a=np.fromfile("build/actors.f32",np.float32).reshape(-1,23)
f=a[:,0].max()
hz=30000/1001
changes=collections.defaultdict(list)
records=[]
for k in np.unique(a[(a[:,3]>=1000)|((a[:,3]>=200)&(a[:,3]<300)),3]):
 b=a[a[:,3]==k].astype(float);id=int(k-1000)
 group=(int(id//100)*100 if id>=300 else 50 if id>=50 else 0)
 t=b[:,1];gaps=np.diff(b[:,0])
 if len(b)<2:continue
 pos=b[:,5:8]
 vel=np.diff(pos,axis=0)*hz/gaps[:,None]
 acc=np.linalg.norm(np.diff(vel,axis=0),axis=1)*hz/np.maximum(gaps[1:],gaps[:-1])
 speed=np.linalg.norm(vel,axis=1)
 basis=b[:,8:17].reshape(-1,3,3);basis/=np.linalg.norm(basis,axis=2,keepdims=True).clip(1e-8)
 step=np.linalg.norm(np.diff(basis,axis=0),axis=2).max(1)*57.296*hz/gaps
 peak=lambda vals: (float(vals.max(initial=0)),float(t[vals.argmax()]) if len(vals) else 0)
 coords=(id,group,*peak(speed),*peak(acc),*peak(step),round(float(t[0]),4),round(float(t[-1]),4))
 records.append(coords)
 for i in np.where(gaps!=1)[0]:
    changes[("break",group,round(t[i],1))].append((id,float(gaps[i]),float(speed[i]/hz)))
 for edge,i in (("arrive",0),("leave",-1)):
    z=b[i]
    if z[21]>0 and z[19]>0 and z[0]<f:
        changes[(edge,group,round(t[i],1))].append((id,round(float(1440*abs(z[20]))),tuple(np.round(z[17:19],2).tolist())))
with open('build/wings.tsv','w') as file:
 print('key','group','m/s','at','acc','at','degrees/s','at','first','last',sep='\t',file=file)
 for row in records:print(*row,sep='\t',file=file)
for group in sorted(set(x[1] for x in records)):
 pieces=[x for x in records if x[1]==group]
 print('%3d %3d '%(group,len(pieces)),end='')
 for j in (2,4,6):
    worst=max(pieces,key=lambda row:row[j])
    print('%4d %5d@%.2f'%(worst[0],round(worst[j]),worst[j+1]),end=' ')
 print()
print('Events',len(changes))
for k,entries in sorted(changes.items()):
 if max(x[1] for x in entries)<20 and k[0]!='break':continue
 print(*k,len(entries),max(entries,key=lambda z:z[1]))
