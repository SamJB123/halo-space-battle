import json,sys,hashlib,subprocess as sp
from pathlib import Path
sys.path.insert(0,'production')
import master as m
m.ROOT=Path("build/project31")
dest=Path('film/28-Thumbnails')
tmp=Path('build/threshold/thumbs')
base=Path('reference/threshold')
for d in (dest,tmp): d.mkdir(exist_ok=True)
choices=[
('01-Cairo-Stands',2929,630,2,2848),
('02-Super-MAC',3494,444,0,2752),
('03-Through-the-Fire',7108,244,2,2848),
]
def make():
 out=[]
 for name,f,x,y,w in choices:
    a,b=next((a,b) for a,b in m.spans() if a<=f<b)
    mov=m.part(a,b)
    idx=f-a
    if not mov.with_suffix('.json').is_file():raise FileNotFoundError(mov)
    m.verify(mov,a,b,False)
    if not mov.exists():raise FileNotFoundError(mov)
    h=w*9//16
    assert w%16==0 and w+x<=3840 and h+y<=1608
    vf=(f'crop={w}:{h}:{x}:{y}:exact=1,scale=3840:2160:flags=lanczos+accurate_rnd+full_chroma_int'
        ':in_range=tv:out_range=pc:in_color_matrix=bt709:out_color_matrix=bt601,setsar=1,format=yuvj444p')
    src=['-ss',str(max(0,idx-.01)*1001/30000),'-threads','4','-i',mov]
    temp=tmp/(name+'.jpg')
    sp.run(['ffmpeg','-nostdin','-loglevel','error','-y',*src,'-frames:v','1','-vf',vf,
            '-c:v','mjpeg','-q:v','1','-huffman','optimal','-update','1',temp],check=True)
    info=json.loads(sp.check_output(['ffprobe','-loglevel','error','-show_streams','-of','json',temp]))['streams'][0]
    assert (info['width'],info['height'])==(3840,2160) and info['pix_fmt']=='yuvj444p'
    sp.run(['ffmpeg','-nostdin','-loglevel','error','-xerror','-i',temp,'-f','null','-'],check=True)
    final=dest/temp.name
    if final.exists():
        assert m.digest(final)==m.digest(temp)
    else:temp.replace(final)
    out.append([name+'.jpg',f,round(f*1001/30000,4),f'{w}x{h}+{x}+{y}',str(mov),idx,final.stat().st_size,m.digest(final)])
    print(out[-1][:7])
 (base/'thumbnails.tsv').write_text('file\tframe\tseconds\tsource crop\tsource\tsource frame\tbytes\tsha256\n'+''.join('\t'.join(map(str,r))+'\n' for r in out))
make()


