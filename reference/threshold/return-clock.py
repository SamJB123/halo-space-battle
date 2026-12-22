from pathlib import Path
import numpy as np
a,b=[np.genfromtxt(Path('build/threshold',f'clock-{p}.csv'),delimiter=',',skip_header=1) for p in ['review24','fillet']]
assert a.shape==b.shape==(1325,16) and np.array_equal(a[:,:3],b[:,:3])
print(len(a),'consecutive exposures of return fire, [3649, 4974). Presentation time and simulated time match.')
assert np.all(np.diff(a[:,0])==1)
for label,left,right in [('Camera location',3,6),('Target',6,9),('Field of view',9,10),('Roll',10,11),('Focus',11,12),('Nominal shift',14,16)]:
    d=np.linalg.norm(a[:,left:right]-b[:,left:right],axis=1)
    print(label,'matches',int((d==0).sum()),'of',len(d),'max change %.7g'%d.max())
scale=np.array([216.,216.])
for label,g in [('Preview 24',a),('4K',b)]:
    h=(g[:,12:14]-g[:,14:16])*scale
    v=np.diff(h,axis=0)
    acc=np.diff(v,axis=0)
    print(label,'rms motion %.3f, rms change in motion %.3f, 99th percentile change %.3f px at 432 width'%(
        np.sqrt((v**2).sum(axis=1).mean()),np.sqrt((acc**2).sum(axis=1).mean()),np.percentile(np.linalg.norm(acc,axis=1),99)))
f=4317-3649
print('At 4317, the shift difference at 432 width is %.2f px.'%np.linalg.norm((a[f,12:14]-b[f,12:14])*scale))
# Check the optical move following the guided middle torpedo.
delta=(b[:,3:6]-a[:,3:6])
same_move=np.max(np.linalg.norm(delta-(b[:,6:9]-a[:,6:9]),axis=1))
affected=np.flatnonzero(np.linalg.norm(delta,axis=1)>0)
assert np.all((a[affected,2]>=128.81)&(a[affected,2]<=135.33))
assert same_move<.002 and np.array_equal(a[:,9:12],b[:,9:12]) and np.array_equal(a[:,14:16],b[:,14:16])
print('All camera translations are within the authored pursuit of the middle plasma torpedo. Frames %d to %d.'%(a[affected[0],0],a[affected[-1],0]))
print('Maximum difference in eye and target translations %.4f mm.'%(same_move*1000))

