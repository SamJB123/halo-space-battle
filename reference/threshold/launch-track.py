"""Measure the supplied bomb against its cradle. Fixed to source-frame numbers."""
import numpy as np,cv2,subprocess as sp
from pathlib import Path
cv2.setNumThreads(2)
lo,hi=2506,2553
src='03_Cairo_Closing_1080p.mp4'
mov=np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-ss',str((lo-.01)*1001/30000),'-threads','3','-filter_threads','1','-i',src,
     '-vf','crop=1920:804:0:138,format=yuv420p,extractplanes=y','-frames:v',str(hi-lo),'-f','rawvideo','-']),dtype=np.uint8).reshape(-1,804,1920)
assert len(mov)==hi-lo
ref=mov[0]
yy,xx=np.indices(ref.shape)
body=((xx-802)/311)**2+((yy-305)/206)**2<1
floor=((xx<302)&(yy>68)&(yy<744))|((xx<437)&(yy>556)&(yy<718))|((xx>1554)&(yy<697))
# Between successive frames, use both sides of the deck and the panelling.
# A running transform keeps the hull and the reference masks in their own space.
def track(mask):
    p=cv2.goodFeaturesToTrack(ref,620,.001,9,mask=mask.astype('u1')*255,blockSize=7)
    out=[]
    centre=np.array([802.,305.,1.])
    acc=np.eye(3)
    prev=ref
    for i,img in enumerate(mov):
        n,ok,err=cv2.calcOpticalFlowPyrLK(prev,img,p,None,winSize=(17,17),maxLevel=3)
        ok=(ok[:,0]==1)&(err[:,0]<15)
        points=p[ok];q=n[ok]
        m,inl=cv2.estimateAffinePartial2D(points,q,ransacReprojThreshold=1.25,maxIters=1000)
        acc=np.vstack([m,[0,0,1]])@acc
        delta=acc@centre-centre
        scale=np.hypot(*acc[:2,0])
        theta=np.arctan2(acc[1,0],acc[0,0])*180/np.pi
        out.append([*delta[:2],scale,theta,int(inl.sum())])
        if i:
            active=cv2.warpAffine(mask.astype('u1')*255,acc[:2],(img.shape[1],img.shape[0]),flags=cv2.INTER_NEAREST)
            p=cv2.goodFeaturesToTrack(img,620,.001,9,mask=active,blockSize=7)
        prev=img
    return np.array(out)
front,back=track(body),track(floor)
diff=front-back
out=np.column_stack([np.arange(lo,hi),np.arange(lo,hi)+3480,diff[:,:4],front[:,4],back[:,4]])
np.savetxt('reference/threshold/launch-track.csv',out,fmt=['%d','%d','%.3f','%.3f','%.5f','%.3f','%d','%d'],delimiter=',',header='source,master,x_px,y_px,relative_scale_change,relative_roll_degrees,body_inliers,deck_inliers')
for row in out[::2]:print('%4d %4d %8.2f %8.2f %8.4f %7.2f   %3d %3d'%tuple(row))
