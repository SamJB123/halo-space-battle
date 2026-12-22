"""Export the release, approach and boarding, with original sample offsets.
For review only the short excerpt fades at its head and tail.
"""
from pathlib import Path
import subprocess as sp,sys
sys.path.insert(0,'production')
import master as m
from delivery import write_video
import soundfile as sf
import numpy as np
base=Path('build/kinetic')
preview='--preview' in sys.argv
if preview:
    variant=sys.argv[sys.argv.index('--preview')+1]
    assert variant.isalnum()
m.ROOT=Path('build/project31' if preview else 'build/project35')
first,last=1820,2464
frames=last-first
movie=base/f'The-Boarding-{variant}.mp4' if preview else Path('film/29b-The-Boarding.mp4')
wav=base/(f'tick-{variant}.wav' if preview else 'boarding.wav')
def sample(frame):return (frame*8008+2)//5
with sf.SoundFile(m.AUDIO) as master:
    assert master.samplerate==48000 and master.channels==2
    master.seek(sample(first))
    signal=master.read(sample(frames),dtype='float64')
    assert len(signal)==sample(frames)
    a,b=sample(6),sample(9)
    signal[:a]*=np.sin(np.linspace(0,np.pi/2,a)[:,None])**2
    signal[-b:]*=np.cos(np.linspace(0,np.pi/2,b)[:,None])**2
    sf.write(wav,signal,48000,subtype='PCM_24')
sources=[]
if preview:
    sources=[(base/f'tick/build/launchtick{variant}.mp4',first,first,last)]
else:
    for a,b in m.spans():
        if b<=first or a>=last:continue
        sources.append((m.verify(m.part(a,b),a,b,False),a,max(first,a),min(last,b)))
def feed(sink):
    total=0
    for part,origin,lo,hi in sources:
        assert lo==first+total
        vf=f'trim=start_frame={lo-origin}:end_frame={hi-origin},setpts=PTS-STARTPTS'
        cmd=['ffmpeg','-v','error','-nostdin','-xerror','-threads','3','-filter_threads','2','-i',part,
             '-an','-vf',vf,'-frames:v',str(hi-lo),'-fps_mode','passthrough',
             '-c:v','rawvideo','-threads:v','1','-pix_fmt',fmt,'-f','rawvideo','-']
        sp.run(cmd,stdout=sink,check=True)
        total+=hi-lo
    assert total==frames
fmt='yuv420p' if preview else 'yuv422p10le'
size='1920x804' if preview else '3840x1608'
args=['-f','rawvideo','-framerate','30000/1001','-video_size',size,'-pixel_format',fmt,
      '-color_range','tv','-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-i','pipe:0','-i',wav]
write_video(movie,frames,preview,'fast' if preview else 'slow',14,args,True,feed,3 if preview else 6)
sp.run([sys.executable,'production/verify_movie.py',movie,str(first),str(last)],check=True)
