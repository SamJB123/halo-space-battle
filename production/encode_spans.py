"""Encode a single MP4 while the ProRes intervals are rendering.

The source comes from the same verified video packets used by master.join.
Keep one continuous encoder and one AAC timeline. Only uncompressed raw
10-bit pictures are sent through the pipe, in the order of the manifest.
"""
from pathlib import Path
import argparse, time, json, subprocess as sp
import master as m
from delivery import write_video

def encode_spans(root,out,hd,threads,limit):
    m.ROOT=root
    settings=m.seal()
    token=m.digest(root/'manifest.json')
    n=limit or m.SPANS[-1]
    if not 0<n<=m.SPANS[-1]:raise ValueError(n)
    def feed(sink):
        for a,b in m.spans():
            if a>=n:break
            part=m.part(a,b)
            started=time.monotonic()
            while not part.with_suffix('.json').is_file():
                if time.monotonic()-started>7200:raise TimeoutError(part)
                time.sleep(2)
            m.match(settings,m.manifest())
            m.require(m.digest(root/'manifest.json')==token,'Source revision changed')
            m.verify(part,a,b,False)
            end=min(b,n)
            cmd=['ffmpeg','-v','error','-nostdin','-xerror','-threads','3','-i',part,
                 '-map','0:v:0','-an','-sn','-frames:v',str(end-a),'-fps_mode','passthrough',
                 '-c:v','rawvideo','-threads:v','1','-pix_fmt','yuv422p10le','-f','rawvideo','-']
            sp.run(cmd,stdout=sink,check=True)
            print(time.strftime('%H:%M:%S UTC',time.gmtime()),'Passed full-quality frames',a,'to',end-1,flush=True)
        m.match(settings,m.manifest())
    args=['-f','rawvideo','-framerate','30000/1001','-video_size','3840x1608',
          '-pixel_format','yuv422p10le','-color_range','tv','-colorspace','bt709',
          '-color_trc','bt709','-color_primaries','bt709','-i','pipe:0','-i',m.AUDIO]
    write_video(out,n,hd,'slow',None,args,True,feed,threads)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path)
    p.add_argument('out',type=Path)
    p.add_argument('--hd',action='store_true')
    p.add_argument('--threads',type=int)
    p.add_argument('--limit',type=int)
    encode_spans(**vars(p.parse_args()))
