"""Generate the editor's mapped, seekable native-rate playthrough."""
import argparse
import json
import mmap
from pathlib import Path
import struct
import subprocess as sp
from fractions import Fraction

root=Path(__file__).resolve().parents[1]
cache=root/'build'


def make(movie, *, first=0, last=None, test=False):
    listing=sp.check_output([str(cache/'render'),'--cuts-native'],text=True,cwd=root).splitlines()
    expected=int(listing[-1].split('\t')[1])
    probe=sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_streams','-of','json',str(movie)])
    source=json.loads(probe)['streams'][0]
    if Fraction(source['avg_frame_rate']) != Fraction(30000,1001):
        raise ValueError('Playback needs the native frame clock')
    frames=int(source['nb_frames'])
    if last is None:
        last=frames
    if not test and (first!=0 or last!=expected or frames!=expected):
        raise ValueError(f'The approved playback needs exactly {expected} frames')
    name='test-playback' if test else 'playback'
    pic=cache/(name+'.mjpg.next')
    index=cache/(name+'.idx.next')
    # Decode with the BT.709 matrix. JPEG viewers use the full-range
    # JPEG matrix. No chroma subsampling of the tiny compositor overlays.
    vf=(f'trim=start_frame={first}:end_frame={last},'
        'scale=1280:536:flags=lanczos:in_color_matrix=bt709:out_color_matrix=bt601:out_range=pc,'
        'format=yuvj444p')
    sp.run(['ffmpeg','-nostdin','-v','error','-xerror','-i',str(movie),'-an','-sn',
            '-map','0:v:0','-vf',vf,'-fps_mode','passthrough','-c:v','mjpeg','-q:v','3',
            '-f','mjpeg','-y',str(pic)],check=True)
    offsets=[0]
    with pic.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as data:
        while offsets[-1]<len(data):
            cursor=offsets[-1]
            if data[cursor:cursor+2]!=b'\xff\xd8':
                raise ValueError(f'Bad JPEG at byte {cursor}')
            end=data.find(b'\xff\xd9',cursor+2)
            if end<0:
                raise ValueError('Truncated JPEG stream')
            offsets.append(end+2)
        if len(offsets)!=last-first+1:
            raise ValueError(f'Found {len(offsets)-1} pictures, expected {last-first}')
    index.write_bytes(struct.pack('<'+'Q'*len(offsets),*offsets))
    pic.replace(cache/(name+'.mjpg'))
    index.replace(cache/(name+'.idx'))
    print(f'Indexed {len(offsets)-1} native frames, {offsets[-1]/1048576:.1f} MiB.')


if __name__=='__main__':
    arg=argparse.ArgumentParser()
    arg.add_argument('movie',type=Path)
    arg.add_argument('--test',action='store_true',help='Write to a separate cache for validation')
    arg.add_argument('--first',type=int,default=0)
    arg.add_argument('--last',type=int)
    make(**vars(arg.parse_args()))

