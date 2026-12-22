from pathlib import Path
import hashlib, numpy as np
p=Path('build/threshold')
ids=list(map(int,Path("reference/threshold/pixel-frames.txt").read_text().split()))
a,b=[np.memmap(p/f'compare{n}.raw',dtype='<u2',mode='r').reshape(len(ids),428,1024,4) for n in (28,29)]
print('Camera / archived 28 vs current 29. 1024 x 428, 8 samples, 3072 solar map, uncompressed RGBA 16 bits')
for f,x,y in zip(ids,a,b):
 d=np.abs(x.astype(np.int32)-y.astype(np.int32))
 print('%d: identical %s, max %d, average %.8f in 16-bit codes'%(f,np.array_equal(x,y),d.max(),d.mean()))
print('before',hashlib.sha256(a.tobytes()).hexdigest())
print('after ',hashlib.sha256(b.tobytes()).hexdigest())
