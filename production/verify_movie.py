"""Decode through the last frame, compare stream clocks and review the biggest changes."""
from fractions import Fraction
from pathlib import Path
import numpy as np, subprocess as sp,sys,json
file=Path(sys.argv[1])
origin=int(sys.argv[2]) if len(sys.argv)>2 and sys.argv[2]!='--silent' else 0
d=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(file)]))
v=next(s for s in d['streams'] if s['codec_type']=='video')
silent='--silent' in sys.argv
if silent:sys.argv.remove('--silent')
a=next((s for s in d['streams'] if s['codec_type']=='audio'),None)
if silent:
    assert a is None
    print(v['width'],v['height'],v['nb_frames'],v['avg_frame_rate'],v['duration'],'silent')
fps=Fraction(v['avg_frame_rate'])
if not silent:print(v['width'],v['height'],v['nb_frames'],fps,v['duration'],a['codec_name'],a['channels'],a['duration'])
if not silent:assert abs(float(a['duration'])-float(v['duration']))<1./float(fps)+.001 and a['channels']>=2
if not silent:assert abs(float(a.get('start_time',0))-float(v.get('start_time',0)))<1./float(fps)+.001
assert fps in (25,Fraction(30000,1001))
N=int(v['nb_frames'])
if len(sys.argv)>3:assert N==int(sys.argv[3])-origin
process=sp.Popen(['ffmpeg','-nostdin','-xerror','-loglevel','error','-i',str(file),'-map','0:v:0','-an','-sn','-vf','scale=288:120:flags=fast_bilinear,format=gray','-fps_mode','passthrough','-f','rawvideo','-'],stdout=sp.PIPE)
prev=None
data=[]
for i in range(N):
    pixels=process.stdout.read(288*120)
    if len(pixels)!=288*120:raise ValueError(f'Cannot decode frame {i}')
    thumb=np.frombuffer(pixels,dtype='uint8').astype('f')
    change=np.mean(abs(thumb-prev)) if i else 0
    data.append((i+origin,(i+origin)/float(fps),thumb.mean(),thumb.max(),change))
    prev=thumb
assert not process.stdout.read(1)
assert process.wait()==0
data=np.asarray(data)
np.savetxt('build/'+file.stem+'-qc.csv',data,fmt=['%d','%.4f','%.3f','%d','%.4f'],delimiter=',',header='frame,seconds,luma,peak,delta')
print('Biggest jumps',[(round(float(data[i,1]),3),round(float(data[i,4]))) for i in np.argsort(-data[:,4])[:16]])
print('Black frames',np.sum(data[:,3]<8),'static pairs',np.sum(data[1:,4]<.0001))
if not silent and Path('build/render').exists():
    cuts=sp.check_output(['./build/render','--cuts-native' if fps!=25 else '--cuts'],text=True).splitlines()
    bounds={int(z.split()[0]) for z in cuts}
    suspects=[i for i in np.argsort(-data[:,4])[:700] if data[i,4]>32 and not any(abs(i+origin-b)<=1 for b in bounds)]
    print('Review flashes or internal source edits',[(round(float(data[i,1]),3),round(float(data[i,4]))) for i in suspects[:20]])
if not silent:sp.run(['ffmpeg','-nostdin','-xerror','-v','error','-i',str(file),'-map','0:a:0','-vn','-f','null','-'],check=True)

