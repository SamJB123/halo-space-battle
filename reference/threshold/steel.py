"""Compare the revised shot with the first 4K print at full frame indices."""
from pathlib import Path
import numpy as np
import json, subprocess as sp
import sys
sys.path.insert(0,"production")
import master as m
out=Path('reference/threshold')
def samples(scene):
    path=Path('build',scene,'02340-02599.mov')
    assert path.with_suffix('.json').exists()
    p=sp.Popen(['ffmpeg','-v','error','-nostdin','-xerror','-ss',str(54.989*1001/30000),'-threads','2','-filter_threads','1','-i',path,
              '-frames:v','85','-vf','scale=960:402:flags=area,format=yuv420p,extractplanes=y','-pix_fmt','gray','-fps_mode','passthrough','-f','rawvideo','-'],stdout=sp.PIPE,bufsize=4<<20)
    for _ in range(85):
        buf=p.stdout.read(960*402)
        yield np.frombuffer(buf,dtype='uint8').reshape(402,960).astype(np.int16)
    assert p.wait()==0
rows=[]
spatial=np.zeros((402,960),np.uint8)
for f,(u,v) in enumerate(zip(samples('project29'),samples('project30'),strict=True),2395):
    d=np.abs(v-u)
    core=d>6
    yy,xx=np.where(core)
    box=[xx.min(),yy.min(),xx.max(),yy.max()] if xx.size else [-1,-1,-1,-1]
    rows.append([f,d.mean(),d.max(),core.mean()*100,*box])
    spatial=np.maximum(spatial,d.astype(np.uint8))
    if f in [2395,2396,2478,2479]:assert not np.any(d),f
np.savetxt(out/'Steel.csv',rows,fmt=['%d','%.6f','%d','%.6f']+['%d']*4,delimiter=',',header='exposure,mean_absolute_change,peak_change,percent_above_six,x0,y0,x1,y1')
r=np.array(rows)
y,x=np.where(spatial>6)
print("Changed area above 6 code values at 960 x 402. Bounds", x.min(),y.min(),x.max(),y.max())
print("Peak frame coverage %.4f%%, frame %d"%(r[:,3].max(),r[r[:,3].argmax(),0]))
print("Frames 2395, 2396, 2478 and 2479 have identical luma.")
assert x.min()>140 and x.max()<560
# In the last push the foot of the blackened plate meets the lower frame
# edge. Measure that faint tail separately from the primary contact.
print('Lower 12 lines, peak luma change', int(spatial[-12:].max()))
main_y,main_x=np.where(spatial>24)
print('Strong changes above 24 codes. Bounds',main_x.min(),main_y.min(),main_x.max(),main_y.max())
assert y.min()>5 and spatial[-12:].max()<24 and main_y.max()<395
assert r[:,3].max()<5
pk=[line for line in (out/'cutter-packets.tsv').read_text().splitlines() if line.startswith('2458\t')][0].split('\t')
assert pk[-1]==m.digest('build/threshold/rim2458.icpf')
print('Shared reference frame 2458 matches the new master packet.')

