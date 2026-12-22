"""Make a local timing and source reference for the supplied film."""
import cv2 as cv, numpy as np, os, subprocess as sp
from PIL import Image,ImageDraw
from scipy.signal import find_peaks
from scipy.io import wavfile
os.makedirs("reference",exist_ok=True)
name='Halo Space Battle.mp4'
v=cv.VideoCapture(name)
frames=[]
while True:
    ok,im=v.read()
    if not ok: break
    frames.append(cv.cvtColor(im,cv.COLOR_BGR2RGB))
f=np.asarray(frames)
diff=np.mean(np.abs(np.diff(f[:,::5,::5].astype('f'),axis=0)),axis=(1,2,3))
peaks=find_peaks(diff,distance=12,prominence=7)[0]+1
print(len(f),[(round(i/25,2),round(diff[i-1])) for i in peaks])
def sheet(name,times,cols,w=244,boost=1):
    h=int(w*.75)
    out=Image.new('RGB',(w*cols,(h+16)*((len(times)+cols-1)//cols)))
    d=ImageDraw.Draw(out)
    for j,t in enumerate(times):
        idx=round(t*25)
        x=j%cols*w;y=j//cols*(h+16)
        im=f[idx]
        if boost!=1: im=np.uint8(255*(im/255)**boost)
        out.paste(Image.fromarray(im).resize((w,h)),(x,y))
        d.text((x+2,y+h),f'{idx/25:7.2f}    frame {idx}',fill='#c1d0e1')
    out.save('reference/'+name+'.jpg',quality=93)
for i in range(0,270,45):sheet('reel%d'%i,np.arange(i,i+45,1.5),5,224,.72)
sheet('orbital',[48.88,50,51,53,56,57,59,61,64.2,67,69,70.8,73,76.8,79,81,86,88,90,91,96,98,101,105,109,114,117,119,121,124],5,260,.63)
sheet('ident',[135,139,141,146,150,154,167,169,173,174,177,179,183,186,189,192,194,197,198,200,201,203,204,207,209,210,212,215,217,219,221,224,226,230,236,239],6,230,.54)
sp.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-i',name,'-ar','48000','-c:a','pcm_s24le','build/original.wav'],check=True)
