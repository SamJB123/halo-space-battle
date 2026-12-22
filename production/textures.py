"""Tileable armour / nanolaminate material atlases, decals and data for Metal."""
import cv2 as cv
import numpy as np
from PIL import Image,ImageFont,ImageDraw
from pathlib import Path
from math import *
import random
path=Path('build')
path.mkdir(exist_ok=True)
def save(name,a):
    print(name,a.shape)
    with open(path/(name+'.tex'),'wb') as f:
        f.write(np.array([a.shape[1],a.shape[0]],np.int32).tobytes())
        a.astype('uint8').tofile(f)
def nasa():
    day=cv.imread('assets/earth.jpg')
    bare=cv.resize(cv.imread('assets/base.jpg'),day.shape[:2][::-1],interpolation=cv.INTER_CUBIC)
    # Estimate white-cloud opacity from the cloudy / fair-weather NASA pair.
    # Use the quietest component of the difference to avoid inventing thin
    # cloudbanks along the boundaries of coasts and the Red Sea.
    diff=cv.subtract(day,bare)
    r=np.amin(diff,axis=2).astype('float32')
    b=np.amax(diff,axis=2).astype('float32')
    light=np.amin(bare,axis=2)
    alpha=np.clip((.42*r+.58*b-6.)/(265.-light*.81)*1.21,0,1)
    alpha=cv.GaussianBlur((alpha*255).astype('uint8'),(3,3),.43)
    # Full-colour 2 km October geography, with a separate cloud optical depth.
    topo=cv.imread('assets/world.topo.200410.3x21600x10800.jpg')
    target=(16384,8192)
    land=cv.resize(topo,target,interpolation=cv.INTER_AREA)
    water=cv.inRange(land,(0,0,0),(128,41,16))
    # Water in the topographic raster is almost black. Restore coastal sediment.
    shallow=cv.resize(bare,target,interpolation=cv.INTER_LINEAR)
    coast=cv.addWeighted(shallow,.66,land,.34,0)
    cv.copyTo(coast,water,land)
    layer=cv.resize(alpha,target,interpolation=cv.INTER_CUBIC)
    save('planet',np.dstack([land[:,:,::-1],layer]))
def decals():
    from paint import insignia
    im=Image.new('L',(2048,8192))
    insignia(im)
    for i,word in enumerate(['UNSC','142','CAIRO','IN AMBER CLAD','CANBERRA','CA-70','A-01','14D4A1','FFG 142','143','144','02','MALTA','ATHENS','FEELING LUCKY','SAY MY NAME']):
        font=ImageFont.truetype('/System/Library/Fonts/Supplemental/DIN Alternate Bold.ttf' if i!=0 else '/System/Library/Fonts/Supplemental/Arial Black.ttf',340)
        line=Image.new('L',(6000,500));d=ImageDraw.Draw(line)
        x=0
        for a in word:
            d.text((x,0),a,font=font,fill=250)
            x+=d.textlength(a,font=font)+28
        line=line.crop(line.getbbox()).resize((2016,235),Image.Resampling.LANCZOS)
        im.paste(line,(16,i*256+10))
    save('type',np.array(im))
def panels():
    # Greyscale height, albedo, trim mask and lit openings. Each tile spans 96 m.
    n=2048
    seed=np.random.default_rng(813)
    random.seed(813)
    I=random.randint
    a=np.full((n,n,4),(42,65,40,0),np.uint8)
    def rect(x,y,w,h,v):
        if w>0 and h>0:a[y:y+h,x:x+w]=v
    def leaf(x,y,w,h,lv):
        u=I(95,166)
        r=I(105,164)
        col=(u,r,I(74,195),0)
        rect(x,y,w,h,(64,47,50,0))
        k=I(1,3) if min(w,h)>60 else 1
        x+=k;y+=k;w-=k*2;h-=k*2
        if min(w,h)<6:return
        rect(x,y,w,h,col)
        if I(0,8)==1 and w>38 and h>24:
            rect(x+5,y+6,w-10,h-12,(36,40,33,0))
            for j in range(8,h-10,5):rect(x+7,y+j,w-14,3,(87,I(45,110),140,0))
        if I(0,6)==1 and w>12 and h>13:
            rect(x+1,y+4,I(2,6),h-8,(148,200,185,0))
        if min(w,h)>34:
            for xx in [x+5,x+w-7]:
                for yy in [y+5,y+h-7]:
                    rect(xx,yy,2,2,(56,34,50,0))
            if I(0,2)==1:
                j=I(y+8,y+h-11)
                for i in range(x+8,x+w-9,11):
                    rect(i,j,6,3,(80,55,55,0))
                    if I(0,10)>2:rect(i,j+1,5,2,(90,140,98,I(155,255)))
    def split(x,y,w,h,lv):
        if (lv>=2 and I(0,6)<2 and max(w,h)<245) or lv>5 or max(w,h)<48:return leaf(x,y,w,h,lv)
        if w*random.uniform(.5,2)>h:
            u=round(w*random.uniform(.24,.76));split(x,y,u,h,lv+1);split(x+u,y,w-u,h,lv+1)
        else:
            u=round(h*random.uniform(.24,.76));split(x,y,w,u,lv+1);split(x,y+u,w,h-u,lv+1)
    for y in range(0,n,512):
        for x in range(0,n,512):split(x,y,512,512,0)
    a[:,:,1]=np.clip(a[:,:,1].astype(float)+seed.normal(0,9,(n,n)),0,255)
    save('armor',a)
    # Continuous curved mechanical filigree. Tangential grooves are packed with a height mask.
    b=np.full_like(a,(135,125,112,0));random.seed(371)
    def draw(pts,width,color):
        ps=np.int32(pts)
        for i in (-n,0,n):
            for j in (-n,0,n):
                p=ps+[i,j]
                if np.any(p.max(axis=0)<-width) or np.any(p.min(axis=0)>n+width):continue
                cv.polylines(b,[p.astype('int32')],False,color,width,cv.LINE_AA)
    for j in range(75):
        x=I(0,n);y=I(0,n);rad=I(40,290)
        a0=I(0,3)*pi/2;ang=a0+I(1,4)*pi/2
        for i in range(I(1,4)):
            rr=rad+i*12
            pts=[(x+cos(t)*rr,y+sin(t)*rr*.55) for t in np.linspace(a0,ang,62)]
            draw(pts,6,(155,165,167,0));draw(pts,3,(52,65,55,0))
            if i==0 and j%8==1:draw(pts[:I(6,20)],2,(110,103,90,201))
    for j in range(90):
        x,y=I(0,n),I(0,n)
        d=I(80,330)
        pts=[(x,y),(x+d,y),(x+d+45,y+45),(x+d+117,y+45)]
        draw(pts,4,(153,156,175,0));draw(pts,2,(50,55,70,0))
    for j in range(43):
        x,y=I(0,n),I(0,n)
        for i in range(I(2,15)):cv.line(b,(x+i*10,y),(x+5+i*10,y), (122,86,129,I(65,252)),2)
    save('alien',b)
    a=seed.integers(0,256,(128,128,128),np.uint8)
    a.tofile(path/'noise.vol')
if __name__=='__main__':
    nasa();panels();decals()
