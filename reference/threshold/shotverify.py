import sys
from pathlib import Path
sys.path.insert(0,'production')
import numpy as np
import comparecut as c
import master as m
m.ROOT=Path("build/project31")
import json
def compare(name,start,end,path):
    path=Path(path)
    basis=np.stack(list(c.pictures(path,end-start))).astype(np.int16)
    vals=[]
    for a,b in m.spans():
        if a>=end or b<=start:continue
        part=m.part(a,b)
        if not part.with_suffix('.json').exists():break
        for f,frame in enumerate(c.pictures(part,b-a),a):
            if f<start or f>=end:continue
            i=f-start
            j=np.arange(max(0,i-2),min(len(basis),i+3))
            residuals=np.abs(frame-basis[j]).mean(1)
            best=int(np.argmin(residuals))
            mad=residuals[i-j[0]]
            vals.append((f,mad,j[best]-i,mad-residuals[best]))
    rows=np.array(vals)
    assert len(rows)==end-start and np.all(np.diff(rows[:,0])==1)
    print(name,'against verified 4K. Exposures',int(rows[0,0]),'to',int(rows[-1,0]),'count',len(rows))
    print('Mean absolute luma error on a 432x180 reduction, median, p90, p99, maximum',np.round(np.percentile(rows[:,1],[50,90,99,100]),3))
    print('Largest reduction from switching to a neighbouring frame',round(rows[:,3].max(),3),'codes, at',int(rows[rows[:,3].argmax(),0]))
    print('Exposures more than 0.25 codes closer to an adjacent frame',int((rows[:,3]>.25).sum()))
    np.savetxt('reference/threshold/'+name+'.csv',rows,fmt=['%d','%.5f','%d','%.5f'],delimiter=',',header='frame,mean_abs_luma,best_offset,improvement')

targets={
'allguns': (4974,5588,'build/allguns.mp4'),
'escort': (6192,7404,'build/escort.mp4'),
'boarding': (1880,2788,'film/28b-Boarding.mp4'),
'airlock': (5592,6192,'film/28c-The-Airlock.mp4')}
if __name__=='__main__':
    for key in sys.argv[1:]:
        compare(key,*targets[key])
