"""Rank changes within takes in rendered footage, including hidden lighting or framing jumps.

Re-track a new set of features from each exposure in both directions. An
accelerating camera, moving parts, occlusion or a real burst can also give
large residuals. These figures select frames for review, not a cut detector
or a reason to automatically stabilise the film.
"""
from argparse import ArgumentParser
from pathlib import Path
from fractions import Fraction
import json, csv, subprocess as sp
import cv2
import numpy as np

parser=ArgumentParser(description=__doc__)
parser.add_argument("file",type=Path)
parser.add_argument("--start",type=int,default=0)
parser.add_argument("--dest",type=Path)
parser.add_argument("--width",type=int,default=512)
args=parser.parse_args()
cv2.setNumThreads(1)
info=json.loads(sp.check_output(["ffprobe","-v","error","-select_streams","v:0","-show_streams","-of","json",str(args.file)]))["streams"][0]
N=int(info["nb_frames"])
fps=Fraction(info["avg_frame_rate"])
assert fps==Fraction(30000,1001) or fps==25
W=args.width
H=2*round(W*info["height"]/info["width"]/2)
scale=100./W
p=sp.Popen(["ffmpeg","-nostdin","-v","error","-xerror","-i",str(args.file),"-map","0:v:0","-an","-sn",
            "-vf",f"scale={W}:{H}:flags=area,format=gray","-fps_mode","passthrough","-f","rawvideo","-"],stdout=sp.PIPE)
def read():
    data=p.stdout.read(W*H)
    return np.frombuffer(data,dtype="uint8").reshape(H,W)

def velocity(im,pts,adjacent):
    q,ok,err=cv2.calcOpticalFlowPyrLK(im,adjacent,pts,None,winSize=(17,17),maxLevel=3,
        criteria=(cv2.TERM_CRITERIA_EPS|cv2.TERM_CRITERIA_COUNT,17,.017))
    return (q-pts).reshape(-1,2),((ok>0)&(err<13)).flatten()

rows=[]
left,mid=read(),read()
for frame in range(args.start+1,args.start+N-1):
    right=read()
    pts=cv2.goodFeaturesToTrack(mid,maxCorners=267,qualityLevel=.0027,minDistance=7,blockSize=5)
    count=0 if pts is None else len(pts)
    tracks=0
    med=upper=pan=rate=0.
    if count:
        before,a=velocity(mid,pts,left)
        after,b=velocity(mid,pts,right)
        mask=a&b
        tracks=int(mask.sum())
        if tracks:
            acc=(before+after)[mask]*scale
            speed=(after-before)[mask]*(scale*.5)
            rate=np.linalg.norm(speed,axis=1)
            rate=float(np.median(rate))
            med,upper=np.percentile(np.linalg.norm(acc,axis=1),[50,85])
            pan=np.linalg.norm(np.median(acc,axis=0))
    delta=cv2.absdiff(left,mid)
    data=delta.mean()
    flash=(float(mid.mean())-.5*(left.mean()+right.mean()))
    changed=cv2.boxFilter(delta,cv2.CV_32F,(25,25)).max()
    rows.append((frame,frame/float(fps),count,tracks,tracks/max(1,count),rate,med,upper,pan,data,flash,changed))
    left,mid=mid,right
assert not p.stdout.read(1)
assert p.wait()==0
dest=args.dest or Path("build",args.file.stem+"-motion.csv")
with dest.open("w") as f:
    w=csv.writer(f)
    w.writerow(["frame","seconds","corners","tracked","fraction","speed","accel","upper","pan","delta","flash","patch"])
    for row in rows:
        w.writerow([round(float(x),6) if not isinstance(x,int) else x for x in row])
d=np.array(rows)
print("Screen movement in 3-frame tracks as a percent of the image width, per exposure")
for name,col in (("median acceleration",6),("camera acceleration",8),("change of light",10),("picture change",9)):
    j=np.argsort(-np.abs(d[:,col]))
    j=[i for i in j if col>=9 or d[i,3]>30]
    print(name," ".join(f"{int(d[i,0])}/{d[i,col]:.3f}" for i in j[:9]))
print(dest)

