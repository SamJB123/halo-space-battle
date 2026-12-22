# Survey of the helmet in the two supplied Cairo reels. Model coordinates
# in mm. Paired features listed on the wearer's right, then the wearer's
# left, with a dot for a hidden surface. Single values lie on the midline.
import numpy as np
from pathlib import Path
from scipy.optimize import least_squares
from scipy.sparse import lil_matrix
import cv2, sys
ROOT=Path(__file__).resolve().parent.parent
BUILD=ROOT/'build/fitting'
BUILD.mkdir(parents=True,exist_ok=True)
VIEWS=[[3,1482,654,396,526],[3,1516,647,407,517],[3,1448,636,398,502],[3,334,1200,490,903,0.81],[3,420,1160,500,963,0.72],[2,6264,751,509,1000,0.97],[3,2252,957,534,895,0.51],[3,942,642,351,538,0.84],[2,4915,940,322,486],[3,2465,1247,491,885,0.66]]
# initial observation scale, camera azimuth, pitch, bank, optical centre, distance
START=[
(1.085,.0,-.032,-.02,257,208,3900),
(1.09,-.291,.04,-.046,257,254,3900),
(1.105,.242,.057,-.04,246,214,3900),
(1.46,.476,.206,.184,286,206,2500),
(.982,1.444,-.148,.105,273,246,3250),
(1.32,-1.084,.018,-.241,169,162,2300),
(1.05,.141,.05,-.006,246,216,3110),
(1.21,-1.293,.11,-.531,205,211,3400),
(.921,-1.264,-.143,.217,217,231,3690),
(1.162,.029,.443,-.04,279,221,3020)]
# Physical fiducials shared by all shots. Last value is a loose construction
# tolerance, not an absolute, known dimension. A single length fixes scale.
MARKS={
'peak':[259,90,51,14],
'peaktop':[255,115,52,13],
'soffit':[246,86,0,10],
'crown':[40,178,56,16],
'crownstep':[150,147,45,14],
'brow':[237,89,96,14],
'return':[200,91,128,16],
'top':[72,55,137,13],
'elbow':[91,24,138,17],
'cheek':[104,-5,132,13],
'lower':[105,-29,127,15],
'glass':[198,-57,0,9],
'central':[205,-66,33,12],
'chin':[211,-101,20,13],
'jawtip':[186,-177,32,9],
'jawnotch':[190,-166,20,9],
'jawangle':[201,-76,41,12],
'jawedge':[181,-174,44,14],
'cheekridge':[148,-141,73,17],
'tusk':[100,-12,135,15],
'upper':[99,-35,151,6],
'lamp':[99,-65,151,6],
'well':[93,-83,143,10],
'ventnose':[170,-121,65,17],
'ventrear':[106,-89,131,17],
'earfront':[33,98,142,15],
'earlower':[-12,-26,157,16],
'earpoint':[-29,-38,153,14],
'earback':[-44,85,151,15],
'band':[-156,69,92,21],
'bandtip':[-166,24,79,21],
'nape':[-160,-67,75,26],
'apex':[-6,176,0,13],
'viztop':[170,49,86,17],
'vizhip':[158,8,100,15],
'vizbase':[174,-33,80,17],
'vizleft':[193,54,43,13],
'vizline':[196,-41,50,11]}
DATA=[
"""peak 209,99 302,102
peaktop 207,82 306,84
soffit 256,106
crown 202,10 305,13
crownstep 211,48 301,49
brow 142,101 374,103
top 118,144 400,151
elbow 118,195 398,202
cheek 132,218 388,226
lower 136,244 381,251
glass 260,261
central 218,279 304,281
chin 238,316 279,317
jawtip 226,405 294,406
jawnotch 239,393 277,394
jawangle 204,283 309,285
jawedge 210,397 309,399
cheekridge 174,363 346,365
tusk 107,228 406,234
upper 91,253 421,260
lamp 91,284 422,292
well 103,309 409,313
ventnose 174,353 348,355
ventrear 110,307 401,313
viztop 162,168 364,170
vizhip 165,210 361,216
vizbase 178,240 347,244
vizleft 201,150 313,153
vizline 207,253 307,257""",
"""peak 286,151 401,164
peaktop 280,137 396,145
soffit 342,157
crown 239,53 344,59
crownstep 274,104 367,110
brow 213,156 449,176
return 161,167 .
top 151,181 433,198
elbow 150,228 434,253
cheek 171,266 424,278
lower 177,294 420,304
glass 323,324
central 272,335 371,345
chin 302,378 344,379
jawtip 275,462 345,466
jawnotch 292,449 333,452
jawangle 266,339 375,350
jawedge 266,456 360,459
cheekridge 227,414 399,400
tusk 137,271 438,296
upper 121,296 446,317
lamp 120,328 447,349
well 133,350 435,362
ventnose 222,407 401,397
ventrear 150,353 434,365
viztop 215,217 406,231
vizhip 215,255 406,268
vizbase 219,293 393,293
vizleft 268,195 376,204
vizline 264,314 364,321""",
"""peak 121,96 243,102
peaktop 122,80 242,84
soffit 182,104
crown 192,11 304,16
crownstep 172,49 268,51
brow 74,101 319,111
return . 364,130
top 89,150 385,158
elbow 88,201 384,207
cheek 93,227 359,233
lower 99,251 350,264
glass 197,281
central 154,290 238,295
chin 174,328 212,330
jawtip 160,421 225,423
jawnotch 174,408 214,409
jawangle 145,293 249,297
jawedge 149,415 246,416
cheekridge 115,371 288,377
tusk 77,239 390,251
upper 60,263 402,278
lamp 58,295 400,309
well 69,313 384,333
ventnose 111,363 294,373
ventrear 74,318 372,334
viztop 126,181 312,175
vizhip 128,217 319,221
vizbase 137,247 299,253
vizleft 154,150 259,153
vizline 160,267 278,269""",
"""peak 18,199 162,177
peaktop 20,170 157,149
soffit 84,180
brow . 252,148
return . 310,97
top . 311,132
elbow . 313,171
cheek . 306,195
lower . 292,239
glass 151,334
central 101,349 208,341
chin 136,388 181,382
jawtip 155,477 230,465
jawangle 93,363 214,351
jawedge 136,462 239,458
cheekridge . 271,409
tusk 21,227 338,184
upper 9,258 362,227
lamp 10,311 369,264
well 20,323 354,298
ventnose 79,365 268,406
ventrear . 342,305
viztop 62,239 233,195
vizhip 63,268 248,227
vizbase 95,305 230,283
vizleft 104,205 194,192
vizline 106,324 200,313""",
"""peak . 48,170
peaktop . 55,151
soffit 26,177
crown . 243,80
crownstep . 150,111
brow . 104,154
return . 165,155
top . 283,179
elbow . 278,219
cheek . 238,244
lower . 233,271
central . 97,326
chin . 76,358
jawtip . 118,430
jawnotch . 104,422
jawangle . 101,335
jawedge . 131,434
cheekridge . 149,404
tusk . 299,253
upper . 297,278
lamp . 293,308
well . 284,329
ventnose . 153,371
ventrear . 283,329
earfront . 355,180
earlower . 367,269
earpoint . 398,302
earback . 401,170
band . 454,182
bandtip . 478,241
nape . 436,332
apex 284,65
viztop . 182,202
vizhip . 181,227
vizbase . 153,267
vizleft . 131,198
vizline . 121,301""",
"""peak 481,157 .
top 234,126 .
elbow 228,172 .
cheek 269,229 .
lower 266,253 .
central 403,323 .
chin 416,350 .
jawtip 361,448 .
jawnotch 388,439 .
jawangle 402,333 .
jawedge 348,443 .
cheekridge 328,405 .
tusk 202,213 .
upper 193,248 .
lamp 191,287 .
well 196,315 .
ventnose 341,378 .
ventrear 237,322 .
earfront 144,115 .
earlower 113,211 .
earpoint 58,236 .
earback 85,59 .
viztop 373,187 .
vizhip 341,242 .
vizbase 367,286 .
vizleft 315,154 .
vizline 382,295 .""",
"""peak 125,83 254,84
peaktop 129,68 247,67
soffit 194,88
brow 79,81 325,88
return . 377,106
top 124,108 400,120
elbow 125,164 399,151
cheek 128,188 379,190
lower 134,216 377,216
glass 218,251
central 174,258 257,255
chin 190,312 231,310
jawtip 190,401 250,404
jawnotch 201,389 238,390
jawangle 166,274 262,273
jawedge 179,394 263,397
cheekridge 145,345 309,365
tusk 122,196 423,197
upper 112,218 437,225
lamp 110,251 436,262
well 122,272 418,290
ventnose 144,340 315,351
ventrear 124,273 399,288
viztop 155,154 313,154
vizhip 165,195 338,201
vizbase 162,222 301,241
vizleft 176,126 269,127
vizline 180,229 281,229""",
"""peak 474,276 .
peaktop 475,261 .
brow 429,242 .
return 395,220 .
top 207,190 .
elbow 221,214 .
cheek 254,268 .
lower 250,297 .
central 339,377 .
chin 344,409 .
jawtip 275,468 .
jawnotch 287,460 .
jawangle 341,387 .
jawedge 265,462 .
cheekridge 252,446 .
tusk 200,249 .
upper 196,269 .
lamp 187,296 .
well 179,319 .
ventnose 274,402 .
ventrear 199,334 .
earfront 186,162 .
earlower 137,223 .
earpoint 86,228 .
earback 153,119 .
band 49,82 .
bandtip 25,122 .
nape 36,217 .
viztop 354,250 .
vizhip 303,282 .
vizbase 310,335 .
vizline 322,351 .""",
"""peak 415,157 .
peaktop 412,134 .
soffit 440,159
brow 366,149 .
return 315,155 .
top 222,177 .
elbow 228,212 .
cheek 270,237 .
lower 271,259 .
central 392,299 .
chin 404,326 .
jawtip 378,394 .
jawangle 390,312 .
jawedge 370,393 .
cheekridge 351,369 .
tusk 218,247 .
upper 219,267 .
lamp 226,292 .
well 233,311 .
ventnose 347,342 .
ventrear 262,311 .
earfront 152,181 .
earlower 150,264 .
earpoint 118,293 .
earback 104,177 .
band 44,187 .
bandtip 20,244 .
nape 63,305 .
apex 194,75
viztop 327,199 .
vizhip 320,233 .
vizbase 343,263 .
vizleft 287,174 .
vizline 365,266 .""",
"""peak 181,229 333,233
peaktop 182,202 329,207
soffit 252,219
brow 118,211 404,224
top 111,202 429,212
glass 259,356
central 207,373 313,383
chin 241,435 287,438
jawtip 216,494 291,498
jawnotch 230,483 277,485
jawangle 202,388 311,389
jawedge 199,472 312,481
tusk 103,230 438,238
upper 78,251 459,265
lamp 79,288 458,301
well 102,325 435,334
vizhip 150,272 370,276
vizbase 158,304 350,315
vizline 199,340 320,344"""]
LABEL=list(MARKS)
P=np.array(list(MARKS.values()),float)
FIX=P[:,2]==0
# Keep halves of the same front-edge within a few mm of their shared bevel.
LINKS=[('peak','peaktop',4),('upper','lamp',3),('jawtip','jawnotch',4),
       ('jawangle','central',5),('jawedge','jawtip',6),('elbow','top',9),
       ('tusk','upper',7),('well','lamp',6),('top','earfront',10),('vizleft','vizline',12),
       ('lower','cheek',6),('soffit','peak',7)]
def read():
 out=[]
 for i,rows in enumerate(DATA):
  for line in rows.splitlines():
   label,*pairs=line.split()
   high=label in 'jawtip upper lamp tusk chin peak jawangle jawnotch'.split()
   low=label.startswith('viz') or label in 'brow return apex band nape ventrear soffit'.split()
   if len(pairs)!=(1 if FIX[LABEL.index(label)] else 2):raise ValueError((i,line))
   for n,pair in enumerate(pairs):
    if pair=='.':continue
    x,y=map(int,pair.split(','))
    out.append([i,LABEL.index(label),1-2*n,x,y,(2.8 if high else 7.5 if low else 4.3)*(1.48 if i in (3,7,9) else 1.)])
 return np.array(out,float)
R=read()
idx=R[:,0].astype(int)
sel=R[:,1].astype(int)
sym=R[:,2]
screen=R[:,3:5]
std=R[:,5]
C0=np.array(START,float)
C0[:,6]=1000/C0[:,6]
CSTD=np.array([.115,.18,.15,.135,42.,40.,.164])
def basis(C):
 s,az,el,bank,ox,oy,invd=C.T
 ca,ce,cb=np.cos([az,el,bank]);sa,se,sb=np.sin([az,el,bank])
 n=np.stack((ce*ca,se,-ce*sa),axis=1)
 r=np.stack((-sa,np.zeros_like(sa),-ca),axis=1)
 u=np.cross(r,-n)
 r,u=r*cb[:,None]-u*sb[:,None],u*cb[:,None]+r*sb[:,None]
 return n,r,u
def project(C,M):
 n,r,u=basis(C)
 p=M[sel,:3].copy()
 p[:,2]*=sym
 depth=1.-(n[idx]*p).sum(1)*C[idx,6]*.001
 return np.stack((C[idx,4]+(r[idx]*p).sum(1)*C[idx,0]/depth,
                                         C[idx,5]+(-u[idx]*p).sum(1)*C[idx,0]/depth),1)
def optimize():
 m=C0.size
 ic=np.arange(m).reshape(-1,7)
 im=np.arange(P.shape[0]*3).reshape(-1,3)+m
 links=[(LABEL.index(i),LABEL.index(j),v) for i,j,v in LINKS]
 x0=np.r_[C0.flatten(),P[:,:3].flatten()]
 dim=len(x0)
 def unpack(x):
  c=x[:m].reshape(-1,7)
  M=x[m:].reshape(-1,3)
  return c,M
 def objective(x):
  c,M=unpack(x)
  d=M-P[:,:3]
  ps=d/P[:,3:]
  ps[FIX,2]=d[FIX,2]/.006
  cs=(c-C0)/CSTD
  return np.r_[((project(c,M)-screen)/std[:,None]).ravel(),cs.ravel(),ps.ravel(),
    np.hstack([(d[i]-d[j])/v for i,j,v in links]),d[LABEL.index('upper'),2]/.38]
 def solve(x0,d):
  J=lil_matrix((len(objective(x0)),d),dtype=int)
  for a,(i,j) in enumerate(zip(idx,sel)):
   J[a*2:a*2+2,ic[i]]=1
   if d>m:J[a*2:a*2+2,im[j]]=1
  i=len(idx)*2
  J[np.arange(i,i+d),np.arange(d)]=1
  if d>m:
   i+=d
   for a,b,_ in links:
    for c in range(3):J[i+c,[im[a,c],im[b,c]]]=1
    i+=3
   J[i,im[LABEL.index('upper'),2]]=1
  def F(x):return objective(np.r_[x,x0[d:]])
  best=least_squares(F,x0[:d],x_scale='jac',jac_sparsity=J.tocsr(),tr_options={'atol':1e-10,'btol':1e-10},loss='soft_l1',f_scale=1.6,max_nfev=140)
  return np.r_[best.x,x0[d:]]
 x1=solve(x0,m)
 x2=solve(x1,dim)
 return unpack(x1),unpack(x2)
def source(i):
 n,f,x,y,w,*gamma=VIEWS[i]
 cache=BUILD/f'{n}-{f}.png'
 if not cache.exists():
  video=cv2.VideoCapture(str(next(ROOT.glob(f'0{n}_Cairo*.mp4'))))
  video.set(1,f)
  ok,a=video.read()
  video.release()
  if not ok:raise RuntimeError(f)
  cv2.imwrite(str(cache),a)
 frame=cv2.imread(str(cache))
 a=max(0,round(x-w/2));b=max(0,round(y-w/2))
 img=frame[b:b+w,a:a+w]
 img=(np.clip((img.astype('f')/255.)**(gamma[0] if gamma else 1.),0,1)*255).astype('uint8')
 return cv2.resize(img,(512,512),interpolation=cv2.INTER_LANCZOS4)
def report(old,new):
 output='// Generated from the two supplied Cairo cinematics by fit_helmet.py.\n'
 for i,(n,c) in enumerate(zip(basis(new[0])[0],new[0])):
  s,az,el,b,x,y,k=c
  eye=n/k
  output+='    {%s}, // 0%d f%d\n'%(', '.join('%.7ff'%v for v in [*eye,b,np.degrees(2*np.arctan(.256*k/s)),x/256-1,1-y/256]),*VIEWS[i][:2])
 (ROOT/'production/helmet_views.inc').write_text(output)
 from csv import writer
 with (BUILD/'residuals.csv').open('w') as f:
  w=writer(f);w.writerow(['reel','frame','point','side','x','y','x_fit','y_fit','pixel_error'])
  err=[]
  for c,M in [old,new]:
   xy=project(c,M)
   e=np.linalg.norm(xy-screen,axis=1)
   err.append(e)
   print('median %.2f px  p90 %.2f px'%(np.median(e),np.quantile(e,.9)))
  for a,((u,v),i,j,k,(x,y)) in enumerate(zip(xy,idx,sel,sym,screen)):
   w.writerow([*VIEWS[i][:2],LABEL[j],int(k),x,y,round(u,2),round(v,2),round(e[a],2)])
  for i in range(len(DATA)):
   img=source(i)
   cv2.imwrite(str(BUILD/f'source{i:02}.png'),img)
   for j in np.where(idx==i)[0]:
    p=tuple(screen[j].astype(int));q=tuple(np.rint(xy[j]).astype(int))
    cv2.line(img,p,q,(10,50,248),1,16)
    cv2.circle(img,p,4,(12,198,247),1,16)
    cv2.circle(img,q,2,(143,252,35),-1,16)
   cv2.imwrite(str(BUILD/f'markers{i:02}.png'),img)
   print(i,' '.join('%.2f'%z for z in new[0][i]),'   err %.2f'%(np.median(e[idx==i])),','.join('%s-%.1f'%(LABEL[sel[j]],e[j]) for j in np.where((idx==i)&(e>11))[0]))
 np.savez(BUILD/'survey.npz',reference=screen,fit=xy,head=new[1],camera=new[0])
 for label,pos in zip(LABEL,new[1]):print('%-12s'%label,' '.join('%6.1f'%z for z in pos))
if __name__=='__main__':report(*optimize())
