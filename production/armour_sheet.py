"""Camera-matched frames from the supplied films and two model passes."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
base=Path('build/fitting')
out=Path('reference/armour');out.mkdir(exist_ok=True)
def grid(dims,w,h,cols,rows,title,footer,dest):
    bw=48;gap=13
    canvas=Image.new('RGB',(2*bw+(w+gap)*len(cols)-gap,167+(h+gap)*len(rows)+78),(11,15,19))
    d=ImageDraw.Draw(canvas)
    def label(x,y,s,size,bright=True):
        f=ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc',size,index=0)
        d.text((x,y),s,font=f,fill=('#eef2f4' if bright else '#97b1c1'))
    label(bw,34,title,43)
    d.line((bw,101,canvas.width-bw,101),fill=(77,94,101))
    for j,head in enumerate(cols):
        x=bw+(w+gap)*j
        label(x,117,head,24,j==len(cols)-1)
        for i,frame in enumerate(rows):
            which=base/(f'source{frame:02}.png' if dims[j]=='source' else f'{dims[j]}/{frame:02}.png')
            im=Image.open(which).convert('RGB')
            ratio=min(w/im.width,h/im.height)
            im=im.resize((round(ratio*im.width),round(ratio*im.height)),Image.Resampling.LANCZOS)
            canvas.paste(im,(x+(w-im.width)//2,167+i*(h+gap)+(h-im.height)//2))
    label(bw,canvas.height-55,footer,21,False)
    canvas.save(out/dest)
grid(['source','before','markvi'],506,506,['Supplied cinematics','Downrange model','Rebuilt Mark VI'],[2,4,5],
     'Mark VI    /    Helmet study','Opening and closing reels at matched angles. The lighting and backgrounds differ.','Helmet.png')
grid(['first','after'],808,399,['Earlier pose with the new helmet','Articulated neck and revised grips'],[110,112,114],
     'Mark VI    /    Flight posture','Side, front and three-quarter views. The hands now close around the two spines of the charge.','Flight.png')

