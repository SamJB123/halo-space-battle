"""Review a consecutive run of frames for motion and editorial continuity."""
import sys,math
from pathlib import Path
import cv2 as cv
import numpy as np
def run(file,origin,first,last,step=2,cols=6,w=216,rowmax=9):
    cap=cv.VideoCapture(str(file))
    fps=cap.get(cv.CAP_PROP_FPS)
    first,last=[round((t-origin)*fps) for t in [first,last]]
    h=round(w*cap.get(4)/cap.get(3))
    cap.set(1,first)
    n=0; page=0
    for i in range(first,last):
        ok,x=cap.read()
        if not ok:break
        if (i-first)%step:continue
        if n==0:
            board=np.zeros(((h+4)*rowmax,w*cols,3),np.uint8)
        c=n%cols*w;r=n//cols*(h+4)
        board[r:r+h,c:c+w]=cv.resize(x,(w,h),interpolation=cv.INTER_AREA)
        if c==0:cv.putText(board,f'{origin+i/fps:.2f}',(c+3,r+h-2),cv.FONT_HERSHEY_PLAIN,.78,(118,234,255))
        n+=1
        if n>=cols*rowmax or i+step>=last:
            out=Path(f'build/rushes-{page}.jpg')
            cv.imwrite(str(out),board[:r+h],[cv.IMWRITE_JPEG_QUALITY,97])
            print(out)
            page+=1;n=0
    cap.release()
if __name__=='__main__':
    run(sys.argv[1],*map(float,sys.argv[2:5]),*map(int,sys.argv[5:]))

