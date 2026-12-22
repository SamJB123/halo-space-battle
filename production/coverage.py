"""Conform the two additional user-supplied reels. Keep source frame numbers at 30000/1001."""
from pathlib import Path
import cv2 as cv
import numpy as np, subprocess as sp
from PIL import Image,ImageDraw
from scipy.signal import find_peaks
import sys
root=Path('build/conform')
root.mkdir(exist_ok=True,parents=True)
def sheet(n,times,stepw=272,cols=5,name='sample',src=None):
    cap=None if src is not None else cv.VideoCapture(str(next(Path('.').glob(n+'_Cairo*.mp4'))))
    h=round(stepw*9/16)
    img=Image.new('RGB',(cols*stepw,((len(times)+cols-1)//cols)*(h+16)))
    d=ImageDraw.Draw(img)
    for j,t in enumerate(times):
        f=round(t*30000/1001)
        if cap:
            cap.set(cv.CAP_PROP_POS_FRAMES,f)
            ok,im=cap.read()
            if not ok:continue
            shot=cv.cvtColor(im,cv.COLOR_BGR2RGB)
        else:shot=src[f]
        frame=Image.fromarray(shot)
        x=j%cols*stepw;y=j//cols*(h+16)
        if frame.size!=(stepw,h):frame=frame.resize((stepw,h),Image.Resampling.LANCZOS)
        img.paste(frame,(x,y))
        d.text((x+3,y+h),f'{t:.3f}   #{f}',fill='#a8cfe1')
    img.save(root/f'{n}-{name}.jpg',quality=95)
def conform(n):
    file=next(Path('.').glob(n+'_Cairo*.mp4'))
    target=root/(n+'.rgb')
    if not target.exists():
        sp.run(['ffmpeg','-v','error','-i',str(file),'-vf','scale=320:180:flags=area','-pix_fmt','rgb24','-f','rawvideo','-y',str(target)],check=True)
    ar=np.memmap(target,dtype=np.uint8,mode='r').reshape((-1,180,320,3))
    f=ar[:,::3,::4].astype('f')
    diff=np.mean(np.abs(np.diff(f,axis=0)),axis=(1,2,3))
    peaks=find_peaks(diff,distance=7,prominence=7)[0]+1
    np.savetxt(root/(n+'-cuts.csv'),np.c_[peaks,peaks*1001/30000,diff[peaks-1]],fmt='%d,%.4f,%.2f',header='frame,seconds,change')
    print(n,len(ar),len(peaks))
    for i in range(0,len(ar),3000):
        sheet(n,np.arange(i+.05,min(i+3000,len(ar)),120)*1001/30000,248,5,str(i),ar)
if __name__=='__main__':
    if len(sys.argv)>1:
        sheet(sys.argv[1],list(map(float,sys.argv[4:])),int(sys.argv[3]),int(sys.argv[2]))
    else:
        for i in ('02','03'):conform(i)
