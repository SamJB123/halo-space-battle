"""Compare the revised shot with the first 4K print at full frame indices."""
from pathlib import Path
import numpy as np
import json, subprocess as sp
import sys
sys.path.insert(0,"production")
import master as m
out=Path('reference/threshold')
def samples(scene):
    path=Path('build',scene,'05960-06070.mov')
    assert path.with_suffix('.json').exists()
    p=sp.Popen(['ffmpeg','-v','error','-nostdin','-xerror','-ss',str(0.0*1001/30000),'-threads','2','-filter_threads','1','-i',path,
              '-frames:v','110','-vf','scale=960:402:flags=area,format=yuv420p,extractplanes=y','-pix_fmt','gray','-fps_mode','passthrough','-f','rawvideo','-'],stdout=sp.PIPE,bufsize=4<<20)
    for _ in range(110):
        buf=p.stdout.read(960*402)
        yield np.frombuffer(buf,dtype='uint8').reshape(402,960).astype(np.int16)
    assert p.wait()==0
rows=[]
spatial=np.zeros((402,960),np.uint8)
for f,(u,v) in enumerate(zip(samples('project30'),samples('project31'),strict=True),5960):
    d=np.abs(v-u)
    core=d>6
    yy,xx=np.where(core)
    box=[xx.min(),yy.min(),xx.max(),yy.max()] if xx.size else [-1,-1,-1,-1]
    rows.append([f,d.mean(),d.max(),core.mean()*100,*box])
    spatial=np.maximum(spatial,d.astype(np.uint8))
    if f<6003 or f>6040:assert not np.any(d),f
np.savetxt(out/'Lift.csv',rows,fmt=['%d','%.6f','%d','%.6f']+['%d']*4,delimiter=',',header='exposure,mean_absolute_change,peak_change,percent_above_six,x0,y0,x1,y1')
r=np.array(rows)
y,x=np.where(spatial>6)
print("Changed area above 6 code values at 960 x 402. Bounds", x.min(),y.min(),x.max(),y.max())
print("Peak frame coverage %.4f%%, frame %d"%(r[:,3].max(),r[r[:,3].argmax(),0]))
print("Frames 5960, 6002, 6041 and 6069 have identical luma.")
print("All 72 samples outside 6003-6040 have identical luma.")
core_y,core_x=np.where(spatial>16)
print("Peak change",int(spatial.max()),"codes. Bounds above 16 codes",core_x.min(),core_y.min(),core_x.max(),core_y.max())
assert np.array_equal(r[:,0],np.arange(5960,6070))
assert np.any(spatial)
