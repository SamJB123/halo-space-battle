"""Check the sunlit-to-shadow transition reported near second 11.
All locations are in launch review pixels. Use the cinematic frame
numbers, and decode the unletterboxed image down to 1920 x 804.
"""
from pathlib import Path
import sys,subprocess as sp
import numpy as np
base=Path("build/kinetic")
def frames(p,origin):
    start=6128
    end=6144
    cmd=['ffmpeg','-v','error','-nostdin','-ss',str((start-origin-.01)*1001/30000),
         '-i',p,'-frames:v',str(end-start),'-vf','scale=1920:804:flags=area,format=gray',
         '-an','-f','rawvideo','-']
    data=sp.check_output(cmd)
    return np.frombuffer(data,dtype=np.uint8).reshape(end-start,804,1920)
def readout(p,origin):
    a=frames(p,origin)
    left=[]; wing=[]
    for j,im in enumerate(a):
        if j<7:
            x=(30,52,76,96,113,130,143)[j]
            y=737-(j-2)*6
            left.append(im[y-12:y+12,x-12:x+12].mean())
        if j>5:wing.append(im[120:429,288:384].mean())
    return np.array(left),np.array(wing)
if __name__=='__main__':
    for p in map(Path,sys.argv[1:]):
        left,wing=readout(p,5800 if 'Battle-of-Earth' not in p.name else 0)
        print(p)
        for name,o,k in [('near lower casing',6128,left),('adjacent wing',6134,wing)]:
            print(name,o,*np.round(k,2),'  peak step %.3f'%np.abs(np.diff(k)).max())

