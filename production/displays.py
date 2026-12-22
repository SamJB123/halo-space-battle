"""Bridge telemetry. Combine the actual opening performance with the console's video signal."""
from pathlib import Path
import cv2 as cv
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from functools import lru_cache
from math import *
W,H=1440,810
path=Path('build/feeds')
path.mkdir(exist_ok=True,parents=True)
v=cv.VideoCapture('Halo Space Battle.mp4')
mono='/System/Library/Fonts/Menlo.ttc'
sans='/System/Library/Fonts/Supplemental/DIN Alternate Bold.ttf'
cond='/System/Library/Fonts/Supplemental/DIN Condensed Bold.ttf'
@lru_cache(maxsize=None)
def font(face,size):return ImageFont.truetype(face,size)
def label(x,y,text,size=18,color='#b0efff',face=mono,anchor='lt',spacing=0):
    if spacing:
        for a in text:
            d.text((x,y),a,font=font(face,size),fill=color,anchor=anchor)
            x+=d.textlength(a,font=font(face,size))+spacing
    else:d.text((x,y),text,font=font(face,size),fill=color,anchor=anchor)
def ln(x0,y0,x1,y1,col='#3e7786',w=2):d.line((x0,y0,x1,y1),fill=col,width=w)
def rect(x,y,w,h,col):d.rectangle((x,y,x+w,y+h),fill=col)
def brackets(x,y,w,h,m=19,col='#77bfcf'):
    for i in (-1,1):
        for j in (-1,1):
            a=x+i*w/2;b=y+j*h/2
            ln(a,b,a-i*m,b,col);ln(a,b,a,b-j*m,col)
def base(i,channel=False):
    t=i/25
    warm='#ffa752' if channel else '#95d4e8'
    rect(0,0,W,71,'#081822');rect(0,H-68,W,68,'#081822')
    label(37,23,'UNSC',32,'#d8f6ff',sans)
    ln(136,19,136,52)
    label(158,26,'CAIRO STATION',24,'#a4c6d5',sans,spacing=4)
    label(439,29,'/    OWP-142',18,'#557986')
    ln(606,36,937,36,'#1c4859')
    for j in range(44):
        x=612+j*7
        ln(x,27,x,43 if j%5==0 else 34,'#376573',1)
    if channel or i%27>4:rect(976,30,11,11,warm)
    label(1004,27,'TAC MAP' if channel else 'CMD LINK',20,warm,sans,spacing=3)
    label(W-37,25,'00:00:%02d.%02d'%(int(t),i%25),23,'#cee3f3',anchor='rt')
    ln(32,69,W-32,69,'#5595a2',1);ln(32,H-68,W-32,H-68,'#5595a2',1)
    label(38,768,'MEDITERRANEAN   /   CLUSTER',17,'#7797a5')
    for j in range(15):
        x=1100+9*j
        h=2+int(abs(sin(t*17+j*.41)*cos(t*3+j*.47))*24)
        rect(x,787-h,5,h,'#e1ab69' if h>21 else '#82c1cd')
    label(W-38,768,'20 OCT 2552',17,'#7797a5',anchor='rt')
    brackets(W/2,H/2,W-75,H-202,20)
    for j in range(29):
        y=151+j*18
        ln(33,y,48 if j%7==0 else 40,y,'#6d9bab',1)
        ln(W-33,y,W-(48 if j%7==0 else 40),y,'#6d9bab',1)
def radar(t):
    # Orthographic section through the local defence cluster. Fifteen capital contacts.
    for x in range(0,W,56):ln(x,0,x,H,'#0d2833',1)
    for y in range(0,H,56):ln(0,y,W,y,'#0d2833',1)
    xx,yy=314,414
    for rr in (235,291,359,462,637,850):
        d.ellipse((xx-rr,yy-rr,xx+rr,yy+rr),outline='#205369',width=1)
    d.ellipse((xx-181,yy-181,xx+181,yy+181),fill='#0e384d',outline='#71cddf',width=3)
    for j in range(-5,6):
        h=j*32;dy=sqrt(181*181-h*h)
        d.ellipse((xx-dy,yy+h-17,xx+dy,yy+h+17),outline='#3c8699',width=1)
        d.ellipse((xx-abs(h),yy-181,xx+abs(h),yy+181),outline='#5195a8',width=1)
    rect(xx-74,yy-19,148,36,'#091925')
    label(xx,yy-11,'EARTH',25,'#b3f4ff',sans,anchor='mt')
    label(72,119,'ORBITAL DEFENSE GRID',26,'#bbe3ed',sans,spacing=3)
    label(74,154,'EARTH   /   SOL',16,'#618c99')
    for j,(name,no) in enumerate([('MALTA','143'),('CAIRO','142'),('ATHENS','144')]):
        x=676-49*abs(j-1);y=221+j*193
        for k in (-1,1):ln(x-22,y+k*4,x+28,y+k*4,'#6dd1dc',3)
        ln(x,y-19,x,y+19,'#97d6db',5);brackets(x,y,63,47,9)
        label(x-51,y-57,name,22,'#9edeeb',sans,spacing=2)
        label(x-51,y+39,'OWP-'+no,15,'#678b94')
    # One marker for every Fifth Fleet vessel. Eight larger bars signify cruisers.
    for k in range(75):
        j=k%3
        r=k//3
        x=748-49*abs(j-1)+r%5*22+sin(r*10+j)*4
        y=221+j*193+(r//5-2)*19+sin(r*1.37+j)*4
        if k<8:
            d.polygon(((x-6,y-3),(x+1,y-3),(x+8,y),(x+1,y+3),(x-6,y+3)),fill='#b4f3ff')
        else:rect(x-3,y-2,6,4,'#6eabbe')
    label(704,119,'FIFTH FLEET   075',24,'#b5eff9',sans,spacing=2)
    label(705,154,'08 CA  /  67 FFG',16,'#7ac2d7')
    for j in range(15):
        x=1120+(j%3)*84+sin(j*.89)*27-9*t;y=228+84*(j//3)+21*sin(j*.83)
        m=14 if j in (1,9) else 8
        col='#ffd186' if m>10 else '#ee824f'
        d.polygon(((x-m,y),(x,y-.75*m),(x+m,y),(x,y+.75*m)),fill=col)
        ln(x+12,y,x+52,y,'#91543a',1)
        if m>10:brackets(x,y,43,31,8,col)
        if t>.36:
            for k in range(5):
                u=(.072*j+.052*k+.175*t)%1
                b=696-53*abs(j%3-1);h=221+(j%3)*193
                a=1-u;cy=y*a+h*u+sin(j*3.92+2*k)*65*sin(pi*u)
                cx=x*a+b*u
                ln(cx,cy,cx+10,cy+(y-h)/52,'#ffa859',3)
    label(1085,119,'CONTACTS   015',24,'#ffbd76',sans,spacing=2)
    label(1086,154,'02 CAS  /  13 CCS',16,'#b67253')
    if t>.46:
        rect(805,626,491,62,'#3a2620');rect(805,626,6,62,'#ffb775')
        label(835,644,'BOARDING CRAFT',28,'#ffc58b',sans,spacing=4)
        label(1268,647,'INBOUND',17,'#ffa270',anchor='rt')
    x=int((t*119)%W);ln(x,0,x,H,'#356479',1)
def wanted(i):
    return i<104 or 327<=i<473 or 651<=i<1003
for i in range(1003):
    ok,im=v.read()
    if not ok:break
    if not wanted(i):continue
    chart=695<=i<820
    if chart:
        screen=Image.new('RGB',(W,H),'#061623');d=ImageDraw.Draw(screen)
        radar(i/25-27.8)
    else:
        img=im[38:251,3:379,::-1]
        img=cv.bilateralFilter(img,5,19,2)
        img=cv.resize(img,(W,H),interpolation=cv.INTER_CUBIC)
        l=cv.cvtColor(img,cv.COLOR_RGB2GRAY).astype('float32')
        # Preserve the hologram and visor colour in a cool monochrome transfer.
        k=.54 if i>895 else .19
        img=(l[...,None]*np.float32([.57,.95,1.10])*(1-k)+img*k)*1.12+np.float32([1,9,14])
        screen=Image.fromarray(np.clip(img,0,255).astype('uint8'))
        d=ImageDraw.Draw(screen)
    base(i,chart)
    if not chart:
        role='AI   /   CORTANA' if i<104 else 'STATION COMMAND'
        label(711,766,role,21,'#b4d9de',sans,anchor='mt')
    out=np.array(screen.convert('RGBA'))
    out.tofile(path/f'{i:04d}.rgba')
