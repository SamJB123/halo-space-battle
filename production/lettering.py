"""Local type plate for the quay, the highway and the aircraft."""
import struct
from PIL import Image, ImageFont, ImageDraw
from pathlib import Path

# 2:1 sheet. Each of the 32 slots is an independent 4:1 sign.
face=Path('/System/Library/Fonts/Supplemental')
strong='DIN Alternate Bold.ttf'
tall='DIN Condensed Bold.ttf'
def line(draw,text,x,y,w,h,font=strong,tracking=.018,index=0):
    im=Image.new('L',(7200,396))
    brush=ImageDraw.Draw(im)
    font=ImageFont.truetype(str(face/font),282,index=index)
    px=20
    for ch in text:
        brush.text((px,18),ch,font=font,fill=255)
        px+=tracking*282+brush.textlength(ch,font=font)
    im=im.crop(im.getbbox())
    draw.paste(im.resize((int(w),int(h)),Image.Resampling.LANCZOS),(int(x),int(y)))
def slot(i):
    im=Image.new('L',(1024,256))
    brush=ImageDraw.Draw(im)
    if i<6:
        brush.rounded_rectangle((17,12,1006,243),10,outline=255,width=6)
        row=[('NEW MOMBASA','CITY CENTRE'),('KILINDINI','DOCKS'),('MOMBASA','ISLAND'),('BANDARI','PORT'),('OLD MOMBASA','OLD TOWN'),('AIRPORT','CARGO')][i]
        line(im,row[0],162,41,579,102)
        line(im,row[1],165,167,min(387,len(row[1])*37),39)
        brush.line((104,181,104,72),255,width=17)
        brush.polygon([(66,93),(104,49),(142,93)],255)
        brush.rounded_rectangle((832,64,955,188),12,outline=255,width=4)
        line(im,str(i+1).zfill(2),858,84,75,82)
    else:
        signs=['','', '', '', '', '', 'BANDARI','MOMBASA','KILINDINI','UDA','LIWATONI','D77-TC','MARINES','DANGER','CAUTION',
            'INTAKE','NO STEP','D-77','LIFT','STAND CLEAR','KEEP CLEAR','RESCUE','UNSC','CAR 04','PORT AUTHORITY','EXIT','KWAHERI',
            '02','07','03','THE BATTLE OF EARTH','A FAN REMASTER']
        w=908 if i not in (9,18,23,25,27,28,29) else 537
        if i<30:
            line(im,signs[i],(1024-w)//2,41,w,174,tall,.056)
        else:
            line(im,signs[i],58,58,908,139,'/System/Library/Fonts/Avenir Next.ttc',.29 if i==30 else .234,5)
    return im
if __name__=='__main__':
    # Each strip has an 8 px transparent guard for the trilinear sampler.
    im=Image.new('L',(2048,4096))
    for i in range(32): im.paste(slot(i),(1024*(i%2),256*(i//2)))
    Path('build/street.tex').write_bytes(struct.pack('<II',*im.size)+im.tobytes())

