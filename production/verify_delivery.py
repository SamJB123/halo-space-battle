"""Examine upload packaging, presentation time, priming and the sample clock.
Use --compare-spans on the master to compare every encoded ProRes packet.
Use verify_movie.py as well to decode the full picture and review changes.
"""
from pathlib import Path
from fractions import Fraction
import argparse
import hashlib
import json
import struct
import subprocess as sp

import numpy as np
import soundfile as sf
from scipy.signal import correlate

def ensure(k,context):
    if not k:raise ValueError(context)
def probe(path,opts):
    return json.loads(sp.check_output(['ffprobe','-v','error',*opts,'-of','json',path]))
def streams(path):
    return {s['codec_type']:s for s in probe(path,['-show_streams'])['streams']}
def boxes(f,start,stop):
    at=start
    while at<stop:
        f.seek(at)
        n,name=struct.unpack('>I4s',f.read(8))
        if n==1:n=struct.unpack('>Q',f.read(8))[0]
        elif n==0:n=stop-at
        ensure(n>=8 and at+n<=stop,(name,at,n,stop))
        yield name,f.tell(),at+n
        at+=n
def layout(path,ns):
    with path.open('rb') as f:
        top=list(boxes(f,0,path.stat().st_size))
        names=[i for i,_,_ in top]
        ensure(names.index(b'moov')<names.index(b'mdat'),names)
        _,start,end=top[names.index(b'moov')]
        for tag,a,b in boxes(f,start,end):
            if tag==b'trak':
                ensure(b'edts' not in [i for i,_,_ in boxes(f,a,b)],'Track contains an edit list')
        f.seek(start)
        data=f.read(end-start)
        ensure(data.count(b'iTunSMPB')==1,'Missing or duplicated gapless playback tag')
        k=data.index(b'iTunSMPB')+8
        n,kind,typ,locale=struct.unpack_from('>I4sII',data,k)
        ensure((kind,typ,locale)==(b'data',1,0),'Incorrect sample gap metadata type')
        fields=[int(token,16) for token in data[k+16:k+n].split()]
        ensure(len(fields)==12 and fields[:4]==[0,0,(-ns)%1024,ns],fields)
        ensure(not any(fields[4:]),fields)
    print('Fast start, no track edits, explicit zero leading samples,',fields[2],'end padding')
def check_timing(path,n,movie):
    info=streams(path)
    v=info['video']
    a=info['audio']
    ensure(len(info)==2,list(info))
    ensure(v['start_pts']==a['start_pts']==0,(v,a))
    ensure(Fraction(v['time_base'])==Fraction(1,30000) and
        Fraction(v['avg_frame_rate'])==Fraction(30000,1001),v)
    ensure(int(v['nb_frames'])==n and int(v['duration_ts'])==n*1001,v)
    ensure((v['width'],v['height']) in [(3840,1608),(1920,804)],v)
    ensure(a['time_base']=='1/48000' and a['sample_rate']=='48000' and a['channels']==2,a)
    ns=(n*8008+2)//5
    ensure(abs(int(a['duration_ts'])-ns)<=1,a)
    if movie:
        ensure(v['profile']=='HQ' and v['pix_fmt']=='yuv422p10le' and
               v['color_range']=='tv' and a['codec_name']=='pcm_s24le',info)
        ensure({v[x] for x in ['color_primaries','color_space','color_transfer']}=={'bt709'},v)
    else:
        ensure(v['codec_name']=='h264' and v['profile']=='High' and v['field_order']=='progressive',v)
        ensure(v['pix_fmt']=='yuv420p' and v['color_range']=='tv' and
            {v[x] for x in ['color_primaries','color_space','color_transfer']}=={'bt709'},v)
        ensure(a['codec_name']=='aac' and a['profile']=='LC',a)
        layout(path,ns)
    packets=probe(path,['-select_streams','v:0','-show_packets','-show_entries','packet=pts,dts,duration,flags'])['packets']
    ensure(len(packets)==n,len(packets))
    order=sorted(packets,key=lambda x:x['pts'])
    ensure(all(p['pts']==i*1001 and p['duration']==1001 for i,p in enumerate(order)),'Presentation time discontinuity')
    ensure(all(p['dts']==packets[0]['dts']+i*1001 for i,p in enumerate(packets)),'Decode time discontinuity')
    keys=[i for i,p in enumerate(order) if 'K' in p['flags']]+[n]
    longest=max(np.diff(keys))
    ensure(keys[0]==0 and longest<=(1 if movie else 15),('key interval',longest))
    print(f"{v['codec_name']} {v['width']}x{v['height']} {int(v['bit_rate'])/1e6:.2f} Mbps, {a['codec_name']} {int(a['bit_rate'])/1e3:.0f} kbps")
    print('All',n,'video timestamps at 1001/30000 s. Maximum keyframe interval',longest,'frames')
    return ns
def sound(path,n,movie,native=None):
    x,sr=sf.read('build/mix.wav',frames=n,dtype='float32')
    ensure(sr==48000 and len(x)==n,len(x))
    if native:
        print('Native decode')
        y=np.fromfile(native,np.float32).reshape(-1,2)
        ensure(len(y)==n,(len(y),n))
    else:
        print('FFmpeg decode')
        y=np.frombuffer(sp.check_output(['ffmpeg','-v','error','-xerror','-i',path,'-map','0:a:0','-f','f32le','-']),np.float32).reshape(-1,2)
    ensure(abs(len(y)-n)<=1,(len(y),n))
    width=min(len(y),n)
    err=np.max(np.abs(y[:width]-x[:width]))
    peak=np.max(abs(y))
    print('PCM samples per channel',len(y),'absolute peak %.6f'%peak,'max difference %.7f'%err)
    if movie:
        ensure(len(y)==len(x) and err==0,'PCM master does not match mix')
        return
    ensure(peak<1,'Decode peak at or above full scale')
    for ch in range(2):
        matches=[]
        for p in range(0,width,2*sr):
            a=x[p:p+2*sr,ch].astype(np.float64)
            b=y[p:min(width,p+2*sr),ch].astype(np.float64)
            if len(a)<1024 or np.max(abs(a))<.006:continue
            corr=correlate(b,a,method='fft')
            lag=int(np.argmax(corr))-len(a)+1
            score=corr.max()/np.sqrt(np.sum(a*a)*np.sum(b*b))
            matches.append((score,lag,p/sr))
        ensure(len(matches)>0,'Silent channel')
        print('Channel',ch+1,len(matches),'windows, lowest correlation %.7f at %.3fs'%(min(matches)[0],min(matches)[2]),
              'largest delay in samples',max(abs(k) for _,k,_ in matches))
        ensure(min(matches)[0]>.95 and max(abs(k) for _,k,_ in matches)<=1,'Check the audio alignment')
def payload_hash(path):
    with path.open('rb') as stream:
        packets=probe(path,['-select_streams','v:0','-show_packets','-show_entries','packet=pos,size'])['packets']
        for packet in packets:
            stream.seek(int(packet['pos']))
            data=stream.read(int(packet['size']))
            ensure(len(data)==int(packet['size']),('Incomplete packet',path))
            yield hashlib.sha256(data).digest()
def compare(root,movie,n):
    spans=json.loads((root/'manifest.json').read_text())['parameters']['starts']
    video=payload_hash(movie)
    frame=0
    for a,b in zip(spans,spans[1:]):
        ensure(a==frame,frame)
        path=root/f'{a:05}-{b:05}.mov'
        for packet in payload_hash(path):
            ensure(next(video)==packet,('ProRes packet differs from source span',frame))
            frame+=1
        ensure(b==frame,(path,frame))
    ensure(frame==n and next(video,None) is None,frame)
    print('All',n,'ProRes frames identical to the isolated source packets')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('file',type=Path)
    p.add_argument('--frames',type=int,default=9527)
    p.add_argument('--compare-spans',type=Path)
    p.add_argument('--native-pcm',type=Path,help='Also validate raw 48 kHz stereo float32 from playcheck')
    args=p.parse_args()
    movie=args.file.suffix.lower()=='.mov'
    n=check_timing(args.file,args.frames,movie)
    sound(args.file,n,movie)
    if args.native_pcm:sound(args.file,n,movie,args.native_pcm)
    if args.compare_spans:compare(args.compare_spans,args.file,args.frames)

