from fit_helmet import basis, BUILD
from scipy.spatial.transform import Rotation
from scipy.optimize import least_squares
import numpy as np
cam=np.load(BUILD/"survey.npz")['camera'][[2,8]]
n,r,u=basis(cam)
scale=cam[:,0]*(522/512)*np.array([502/1072,486/962])
cx=261+522*np.array([(cam[0,4]-256)*502/512/1072,((cam[1,4]-256)*486/512+85)/962])
cy=261+522*np.array([((cam[0,5]-256)*502/512+398-568)/1072,((cam[1,5]-256)*486/512+322-501)/962])
# In the 522px upright comparison
L=[
 ["canister",[-211,795,218],[119,202,383,205],[172,171]],
 ["duct",[-274,684,222],[],[132,245]],
 ["rear",[-277,632,220],[],[101,269]],
 ["turn",[-56,722,222],[117,231,385,238],[176,206]],
 ["strap",[103,700,185],[162,272,351,276],[248,251]],
 ["yoke",[145,654,240],[114,279,394,285],[262,271]],
 ["rim",[214,527,200],[117,357,392,357],[294,359]],
 ["clasp",[209,594,0],[262,315],[352,312]],
 ["tip",[237,528,70],[214,357,305,364],[357,368]],
 ["patch",[217,497,115],[196,377,327,379],[353,377]],
 ["bottom",[197,470,145],[152,405,365,409],[326,407]],
 ["strapEdge",[-44,698,224],[114,275,391,278],[168,233]],
 ["peak",[-2,703,391],[56,282,449,295],[212,254]],
 ["cap",[-14,584,463],[14,362,499,369],[210,317]],
 ["cut",[-14,486,454],[],[204,368]],
 ["inset",[-14,348,427],[],[207,451]],
 ["elbow",[-13,310,407],[],[198,471]]]
P=np.array([p for _,p,*_ in L],float)
Q0=np.array([[-.198,-.01,.03,17,811,0],[.23,.08,0,17,811,0]])
def evaluate(c,geo=False,debug=False):
 F=c[:12].reshape(-1,6)
 M=P+c[12:].reshape(-1,3) if geo else P
 error=[]
 for i in [0,1]:
  a,b,d,dx,dy,dz=F[i]
  mat=Rotation.from_euler('YZX',[a,b,d]).as_matrix()
  for j,(name,_,*img) in enumerate(L):
   if not img[i]: continue
   row=[]
   for k,x0,y0 in zip([1,-1],img[i][::2],img[i][1::2]):
    p=mat@(M[j]*np.array([1,1,k])-[dx,dy,dz])-[23,101,0]
    f=scale[i]/(1-n[i]@p*cam[i,6]/1000)
    x,y=cx[i]+p@r[i]*f,cy[i]-p@u[i]*f
    row.extend([round(x-x0),round(y-y0)])
    w=8 if j>11 else 6
    error.extend([(x-x0)/w,(y-y0)/w])
   if debug:print(i,name,*row)
 error.extend(((F-Q0)/[.246,.22,.16,18,22,10]).ravel())
 if geo:
  diff=M-P
  error.extend((diff/[30,39,19]).ravel())
  for a,b in [(0,1),(1,2),(3,4),(4,5),(5,6),(7,8),(8,9),(9,10),(11,3),(12,13),(13,14),(14,15),(15,16)]:
   error.extend((diff[a]-diff[b])/[14,21,16])
 return error
a=least_squares(evaluate,Q0.ravel(),loss="soft_l1",f_scale=1.6).x
b=least_squares(evaluate,np.r_[a,np.zeros(P.size)],args=(True,),loss="soft_l1",f_scale=1.8).x
print(np.round(b[:12].reshape(-1,6),3))
for p,(n,*_) in zip((P+b[12:].reshape(-1,3)).round().astype(int),L):print(n,*p)

