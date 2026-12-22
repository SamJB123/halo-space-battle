#!/bin/bash
# One thumbnail per active shot, and one stereo peak per native exposure.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
./build/render --cuts-native > build/shot-list.tsv
n=$(wc -l < build/shot-list.tsv)
./build/render 256 108 5 -2 0 "$n" 1 0.43 1536 30000/1001 > build/shots.rgba.next 2>build/proxies.log
.venv/bin/python - <<'PY'
import soundfile as sf, numpy as np
from pathlib import Path
music,s=sf.read('build/mix.wav',dtype='float32',always_2d=True)
rows=Path('build/shot-list.tsv').read_text().splitlines()
end=int(rows[-1].split('\t')[1])
assert s==48000 and Path('build/shots.rgba.next').stat().st_size==len(rows)*256*108*4
idx=(np.arange(end+1,dtype=np.int64)*8008+2)//5
assert abs(len(music)-int(idx[-1]))<1602
peak=np.max(abs(music),axis=1)
peak=np.pad(peak,(0,max(0,int(idx[-1])-len(peak))))
np.maximum.reduceat(peak[:idx[-1]],idx[:-1]).astype('f').tofile('build/wave.f32.next')
print(len(rows),'shots,',end,'native frame peaks.')
PY
mv build/shots.rgba.next build/shots.rgba
mv build/wave.f32.next build/wave.f32

