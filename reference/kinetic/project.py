import numpy as np,sys
a=np.loadtxt('build/kinetic/marks'+sys.argv[1]+'.txt',delimiter=',')
frames=np.arange(2556,2644);b=a[frames-2320,1:]
ch=b[:,3:12].reshape(-1,3,3)
p=b[:,12:36].reshape(-1,8,3)
pts=np.concatenate((b[:,:3,None].transpose(0,2,1),p,np.broadcast_to([[-3.594,1.975,-3.38],[-3.594,0,-3.38],[0,0,.15]],(len(b),3,3))),axis=1)
def unit(d):
 return d/np.linalg.norm(d,axis=-1,keepdims=True)
E=b[:,36:39]
d=unit(b[:,39:42]-E)
x=unit(np.cross(d,[0,1,0]))
y=np.cross(x,d)
k=233/np.tan(np.radians(b[:,42])/2)
c=b[:,43:44]
rx=np.cos(c)*x-np.sin(c)*y
ry=np.cos(c)*y+np.sin(c)*x
def calc(pts):
 q=pts-E[:,None,:]
 m=np.einsum("ijk,ilk->ijl",q,np.stack((rx,-ry,d),axis=1))
 return m[:,:,:2]*k[:,None,None]/m[:,:,2:3]+[233,97.56]
u=calc(pts)
if __name__=="__main__":
 print("     bomb   head    hips  L foot  L hand  R foot  R hand   post    sill")
 for j in [2556,2575,2587,2590,2592,2594,2596,2598,2600,2602,2604,2606,2608,2611,2614,2619,2624,2628]:
  t=u[j-2556]
  print(j," ".join("%3d/%3d"%(round(t[i,0]),round(t[i,1])) for i in [0,1,2,3,4,6,7,9,11]))

