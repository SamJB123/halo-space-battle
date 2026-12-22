"""Two extracts of completed frames. Fades belong to this review only."""
from pathlib import Path
import subprocess as sp, sys
sys.path.insert(0,"production")
import master as m
from delivery import write_video
import soundfile as sf
import numpy as np
root=Path("build/project31")
m.ROOT=root
clips=[(1880,2960),(5592,6285)]
base=Path("build/threshold")
wav=base/"review-mix.wav"
movie=Path("film/28d-Boarding-and-Release.mp4")
def sample(f):return (f*8008+2)//5
frames=0
with sf.SoundFile(m.AUDIO,"r") as master, sf.SoundFile(wav,"w",samplerate=48000,channels=2,subtype="PCM_24") as dest:
    assert master.samplerate==dest.samplerate and master.channels==2
    for first,last in clips:
        master.seek(sample(first))
        nf=last-first
        count=sample(frames+nf)-sample(frames)
        signal=master.read(count,dtype="float64")
        assert len(signal)==count
        a,b=sample(9),sample(20)
        signal[:a]*=np.sin(np.linspace(0,np.pi/2,a)[:,None])**2
        signal[-b:]*=np.cos(np.linspace(0,np.pi/2,b)[:,None])**2
        dest.write(signal)
        frames+=nf
assert sf.info(wav).frames==sample(frames)
def feed(sink):
    total=0
    for first,last in clips:
        for a,b in m.spans():
            lo,hi=max(first,a),min(last,b)
            if hi<=lo:continue
            part=m.verify(m.part(a,b),a,b,False)
            vf=[f"trim=start_frame={lo-a}:end_frame={hi-a}","setpts=PTS-STARTPTS"]
            if lo==first:vf.append("fade=in:s=0:n=8")
            if hi==last:vf.append(f"fade=out:s={hi-lo-18}:n=17")
            cmd=["ffmpeg","-v","error","-nostdin","-xerror","-threads","3","-filter_threads","2","-i",part,
                    "-an","-sn","-vf",",".join(vf),"-frames:v",str(hi-lo),"-fps_mode","passthrough",
                    "-c:v","rawvideo","-threads:v","1","-pix_fmt","yuv422p10le","-f","rawvideo","-"]
            sp.run(cmd,stdout=sink,check=True)
            total+=hi-lo
            print(f"Frames {lo} through {hi-1} included, {total} of {frames}",flush=True)
    assert total==frames
args=["-f","rawvideo","-framerate","30000/1001","-video_size","3840x1608",
      "-pixel_format","yuv422p10le","-color_range","tv","-colorspace","bt709",
      "-color_trc","bt709","-color_primaries","bt709","-i","pipe:0","-i",wav]
write_video(movie,frames,True,"fast",14,args,True,feed,3)
sp.run([sys.executable,"production/verify_movie.py",movie,"0",str(frames)],check=True)
