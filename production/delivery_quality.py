"""Measure the encoded picture against the 10-bit master, frame by frame.

Decode the source again using exactly the delivery scale, matrix and chroma
conversion. This isolates the damage from H.264 compression. Separately,
comparecut.py checks that the master itself lines up with the review.
"""
import argparse
import csv
from pathlib import Path
import re
import subprocess as sp
from tempfile import TemporaryDirectory
import numpy as np
from delivery import probe

def values(path,name,n):
    lines=path.read_text().splitlines()
    if len(lines)!=n:raise ValueError((path,n,len(lines)))
    for i,s in enumerate(lines):
        tags=dict(re.findall(r'([A-Za-z_]+):\s*([0-9.+-]+|inf)',s))
        if int(tags['n'])!=i+1:raise ValueError((i,s))
        yield [float(tags[k]) for k in name]

def test(master,file,dest):
    m=probe(master,'v:0')
    v=probe(file,'v:0')
    if (m['codec_name'],m['width'],m['height'])!=('prores',3840,1608):
        raise ValueError('Expected the ProRes master')
    w,h=v['width'],v['height']
    if (w,h) not in [(3840,1608),(1920,804)]:raise ValueError((w,h))
    n=int(v['nb_frames'])
    if n>int(m['nb_frames']) or m['avg_frame_rate']!=v['avg_frame_rate']:
        raise ValueError('Duration mismatch')
    with TemporaryDirectory(dir='build') as tmp:
        a,b=Path(tmp,'psnr.txt'),Path(tmp,'ssim.txt')
        flt=(f'[0:v]trim=end_frame={n},scale={w}:{h}:flags=lanczos+accurate_rnd+full_chroma_int'
             ':in_color_matrix=bt709:out_color_matrix=bt709:in_range=tv:out_range=tv,'
             'setsar=1,format=yuv420p,split[o1][o2];'
             '[1:v]split[r1][r2];'
             f'[r1][o1]psnr=stats_file={a}:shortest=1[p];'
             f'[r2][o2]ssim=stats_file={b}:shortest=1[s]')
        sp.run(['ffmpeg','-nostdin','-loglevel','error','-xerror',
               '-i',master,'-i',file,'-filter_complex',flt,'-map','[p]','-map','[s]',
               '-fps_mode','passthrough','-f','null','-'],check=True)
        x=np.array(list(values(a,['psnr_y','psnr_u','psnr_v','psnr_avg'],n)))
        y=np.array(list(values(b,['Y','U','V','All'],n)))
    if not np.all(np.isfinite(y)) or np.any(np.isnan(x)):
        raise ValueError('Invalid comparison')
    dest.parent.mkdir(exist_ok=True,parents=True)
    with dest.open('w') as f:
        writer=csv.writer(f)
        writer.writerow(['frame','Y_dB','U_dB','V_dB','PSNR_dB','Y_ssim','U_ssim','V_ssim','SSIM'])
        for i,(p,q) in enumerate(zip(x,y)):writer.writerow([i,*p,*q])
    print(file,n,'frames vs',master)
    for label,z in [('PSNR',x[:,-1]),('Luma PSNR',x[:,0]),('SSIM',y[:,-1]),('Luma SSIM',y[:,0])]:
        indices=np.argsort(z)[:8]
        print(label,'median %.5f'%np.median(z),'1st percentile %.5f'%np.percentile(z,1),
            'lowest',', '.join('%d=%.5f'%(f,z[f]) for f in indices))
    print('Total PSNR %.3f dB'%(-10*np.log10(np.mean(10**(-x[:,-1]/10)))),
          'mean SSIM %.6f'%y[:,-1].mean())
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for field in ['master','file','dest']:parser.add_argument(field,type=Path)
    test(**vars(parser.parse_args()))
