"""Check the question against the user-supplied closing reel.
The upper image and sound come directly from the reel. The lower picture
is the corresponding set of frames in the finished HD film. No retiming.
"""
from pathlib import Path
import numpy as np
import soundfile as sf
from scipy.signal import correlate
import sys, subprocess as sp
sys.path.insert(0,'production')
from delivery import reserve,install_tag,probe
folder=Path('reference/answer')
file=folder/'The-Original-Timing.mp4'
work=Path('build/answer')
source=Path('03_Cairo_Closing_1080p.mp4')
film=Path('film/29-The-Battle-of-Earth-HD.mp4')
shift=3480
start=2085
frames=360
def sample(f):return (f*8008+2)//5
samples=sample(frames)
f0=start+shift
assert sample(shift)==5573568
# Set each input a few frames ahead of the selected cut, then use an exact
# native frame index. Seek uses decoded PTS in both files.
def video(f,p):
    return ['-threads','3','-ss', f'{(f-6.01)*1001/30000:.8f}', '-i',p]
flt=('[0:v]trim=start_frame=6:end_frame=366,crop=1920:804:0:138,setsar=1,settb=1/30000,setpts=1001*N[top];'
     '[1:v]trim=start_frame=6:end_frame=366,setsar=1,settb=1/30000,setpts=1001*N[bottom];'
     '[top][bottom]vstack=inputs=2:shortest=1[check]')
wav=work/'unchanged-reel-audio.wav'
data,fs=sf.read('build/03-stereo.wav',start=sample(start),frames=samples,dtype='int32')
assert fs==48000 and len(data)==samples
sf.write(wav,data,fs,subtype='PCM_24')
if not file.exists():
    tmp=work/'The-Original-Timing.mp4'
    sp.run(['ffmpeg','-nostdin','-v','error','-xerror','-y',*video(start,source),*video(f0,film),
        '-i',wav,'-filter_complex_threads','3','-filter_complex',flt,
        '-map','[check]','-map','2:a','-fps_mode','passthrough','-video_track_timescale','30000',
        '-c:v','libx264','-crf','14','-preset','fast','-bf','2','-x264-params','open-gop=0:b-pyramid=none',
        '-g','15','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-pix_fmt','yuv420p',
        '-c:a','aac','-b:a','384k','-ar','48000','-ac','2','-bsf:a',"noise=drop='eq(n,0)'",
        '-movie_timescale','240000','-use_editlist','0','-movflags','+negative_cts_offsets+faststart+write_colr',
        '-metadata','comment='+reserve(samples),tmp],check=True)
    install_tag(tmp,samples)
    tmp.rename(file)
v=probe(file,'v:0');a=probe(file,'a:0')
assert ((v['width'],v['height'])==(1920,1608) and int(v['nb_frames'])==frames and
        v['start_pts']==a['start_pts']==0 and a['duration_ts']==samples and v['duration_ts']==1001*frames)
print('Upper picture and sound',source,start,start+frames)
print('Lower picture',film,f0,f0+frames)
def getpic(p,lo,n,clip):
    return np.frombuffer(sp.check_output(['ffmpeg','-v','error','-xerror','-nostdin','-threads','5',
        '-ss',str(max(0,lo-.01)*1001/30000),'-i',p,'-an','-vf',clip+'scale=256:108:flags=area,format=gray',
        '-frames:v',str(n),'-f','rawvideo','-']),np.uint8).reshape(n,-1).astype('i2')
for p,lo,clip,y in [(source,start,'crop=1920:804:0:138,',0),(film,f0,'',804)]:
    actual=getpic(file,0,frames,f'crop=1920:804:0:{y},')
    ref=getpic(p,lo-1,frames+2,clip)
    diff=np.array([np.mean(np.abs(ref[d:d+frames]-actual),axis=1) for d in range(3)])
    gain=diff[1]-diff.min(axis=0)
    print('Mean errors for previous, intended and next',diff.mean(axis=1),'peak neighbour gain',gain.max(),flush=True)
    assert np.max(gain)<.1 and np.max(diff[1])<1.
def listen(p,a,b):
    return np.frombuffer(sp.check_output(['ffmpeg','-nostdin','-v','error','-xerror','-ss',str(a/48000),
        '-i',p,'-map','0:a','-vn','-af','atrim=end_sample='+str(b-a),'-f','f32le','-']),np.float32).reshape(-1,2)
ref=sf.read('build/03-dialogue.wav',start=sample(start),frames=samples)[0]
for p,k in [(file,0),(Path('film/29-The-Battle-of-Earth-4K.mp4'),sample(f0))]:
    x=listen(p,k,k+samples)
    assert len(x)==samples
    for word,i,j in [('question',2148,2184),('miss',2225,2257),('answer',2288,2310),('release',2317,2331)]:
        a=sample(i-start);b=sample(j-start)
        voice=ref[a:b];mix=x[a:b].mean(axis=1)
        seq=correlate(mix,voice,method='fft')
        lag=int(np.argmax(seq))-len(voice)+1
        print(p.name,word,'samples of offset',lag,'correlation',round(np.corrcoef(mix,voice)[0,1],4))
        assert abs(lag)<=1
print('Verified exact picture and audio alignment to the original question and release.')

