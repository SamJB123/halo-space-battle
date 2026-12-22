"""Create the streaming copy from the finished ProRes master. No network access."""
import argparse
import struct
import os
from pathlib import Path
import subprocess as sp
import json

def _box(tag,payload):
    return struct.pack('>I4s',len(payload)+8,tag)+payload

def gapless_tag(count):
    # No leading AAC frames remain after dropping the priming packet. State
    # that explicitly. Otherwise QuickTime assumes 2112 samples of delay in
    # MP4s without an edit list and advances all the sound by 44 ms.
    text=(f' 00000000 00000000 {(-count)%1024:08X} {count:016X}'+' 00000000'*8).encode('ascii')
    return _box(b'----',_box(b'mean',bytes(4)+b'com.apple.iTunes')+
              _box(b'name',bytes(4)+b'iTunSMPB')+_box(b'data',struct.pack('>II',1,0)+text))

def reserve(count):
    # Reserve an ilst slot of exactly the final length. No sample table,
    # chunk address or media data is moved when the tag is installed.
    return 'AAC_PADDING'.ljust(len(gapless_tag(count))-24,'_')

def install_tag(path,count):
    tag=gapless_tag(count)
    scratch=_box(b'\xa9cmt',_box(b'data',struct.pack('>II',1,0)+reserve(count).encode('ascii')))
    with path.open('r+b') as f:
        n,kind=struct.unpack('>I4s',f.read(8))
        if kind!=b'ftyp' or not 8<=n<=4096:raise ValueError('Bad ftyp')
        f.seek(n)
        length,kind=struct.unpack('>I4s',f.read(8))
        if kind!=b'moov' or not 8<=length<=64*1024*1024:raise ValueError('Expected fast-start MP4')
        offset=f.tell()
        moov=f.read(length-8)
        if len(scratch)!=len(tag) or moov.count(scratch)!=1 or b'iTunSMPB' in moov:
            raise ValueError('Missing or duplicated gapless metadata slot')
        f.seek(offset+moov.index(scratch))
        if f.write(tag)!=len(tag):raise OSError('Metadata write failed')

def probe(path,selector):
    return json.loads(sp.check_output(['ffprobe','-v','error','-select_streams',selector,
                     '-show_streams','-of','json',path]))['streams'][0]
def encode(master,out,hd=False,frames=None,preset='slow',audio=None,level=None):
    v=probe(master,'v:0')
    n=int(v['nb_frames'])
    if frames:n=min(frames,n)
    if v['avg_frame_rate']!='30000/1001' or v['width']!=3840 or v['height']!=1608:
        raise ValueError('Expected full-resolution master at native cadence')
    return write_video(out,n,hd,preset,level,['-i',master]+(['-i',audio] if audio else []),bool(audio))

def write_video(out,n,hd,preset,level,inputs,separate_audio,writer=None,threads=None):
    count=(n*8008+2)//5
    if out.exists():raise FileExistsError(out)
    temp=out.with_suffix('.partial.mp4')
    hd_size='1920:804' if hd else '3840:1608'
    crf=level if level is not None else (15 if hd else 14)
    vf=(f'trim=end_frame={n},scale={hd_size}:flags=lanczos+accurate_rnd+full_chroma_int'
        ':in_color_matrix=bt709:out_color_matrix=bt709:in_range=tv:out_range=tv,setsar=1,format=yuv420p')
    # The native FFmpeg AAC encoder has 1024 samples of priming. Suppress that
    # first packet once, so sample zero, first PTS and the film all agree.
    # Signed composition offsets let reordered pictures start at zero as well.
    command=['ffmpeg','-nostdin','-y','-xerror','-hide_banner','-loglevel','error',
        '-progress','pipe:1','-stats_period','15',*inputs,'-map','0:v:0',
        '-map','1:a:0' if separate_audio else '0:a:0','-map_metadata','-1','-map_chapters','-1',
        '-vf',vf,'-fps_mode','passthrough','-af',f'atrim=end_sample={count},asetpts=PTS-STARTPTS',
        '-c:v','libx264','-preset',preset,'-crf',str(crf),'-pix_fmt','yuv420p',
        '-profile:v','high','-level:v','4.1' if hd else '5.1','-flags','+cgop',
        '-g','15','-keyint_min','7','-bf','2','-refs','5' if not hd else '4',
        '-x264-params','open-gop=0:b-pyramid=none:cabac=1:aq-mode=3:aq-strength=0.83',
        '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
        '-color_range','tv','-chroma_sample_location','left',
        '-video_track_timescale','30000','-c:a','aac','-profile:a','aac_low',
        '-b:a','384k','-ar','48000','-ac','2','-bsf:a',"noise=drop='eq(n,0)'",
        '-movie_timescale','240000','-use_editlist','0','-movflags','+negative_cts_offsets+faststart+write_colr',
        '-metadata','title=The Battle of Earth | A Fan Remaster',
        '-metadata','comment='+reserve(count),temp]
    if threads:
        command[1:1]=['-filter_threads',str(min(3,threads))]
        command[-1:-1]=['-threads:v',str(threads)]
    if writer is None:
        sp.run(command,check=True)
    else:
        with sp.Popen(command,stdin=sp.PIPE) as proc:
            try:
                writer(proc.stdin)
            finally:
                proc.stdin.close()
            if proc.wait():raise sp.CalledProcessError(proc.returncode,command)
    install_tag(temp,count)
    vid=probe(temp,'v:0')
    aud=probe(temp,'a:0')
    if not (vid['nb_frames']==str(n) and vid['start_pts']==aud['start_pts']==0 and
            vid['duration_ts']==n*1001 and abs(aud['duration_ts']-count)<=1):
        raise ValueError((vid,aud))
    os.replace(temp,out)
    print('Encoded',out,flush=True)
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('master',type=Path)
    p.add_argument('out',type=Path)
    p.add_argument('--hd',action='store_true')
    p.add_argument('--frames',type=int)
    p.add_argument('--preset',default='slow')
    p.add_argument('--audio',type=Path,help='For a test encode from a silent segment')
    p.add_argument('--crf',type=float,dest='level')
    encode(**vars(p.parse_args()))

