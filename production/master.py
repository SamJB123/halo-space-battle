"""Resume a locked native-cadence master from independently verified ProRes spans.

Use python production/master.py --root build/project35 to render and verify.
Supply --inspect for a read-only inspection or --join PATH to assemble.
The first run seals the renderer, Metal code, input files and master audio.
A changed version goes to a fresh root. No two processes write the same root.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess as sp
import time

SPANS = [0,448,531,1729,2052,2340,2599,2728,3068,3460,3649,4000,4350,4670,4974,
         5260,5549,5821,5960,6070,6285,6463,6704,6820,6922,7065,7170,7292,7468,
         7691,7802,8053,8183,8389,8490,8721,8980,9155,9330,9527]
PARAMS = dict(width=3840,height=1608,samples=96,shutter="0.47",shadow=6144,
              cadence="30000/1001",starts=SPANS)
RENDER = Path('build/render')
ROOT = Path('build/project35')
AUDIO = Path('build/mix.wav')
def digest(p):
    ret=hashlib.sha256()
    with open(p,'rb') as f:
        for block in iter(lambda:f.read(4<<20),b''):ret.update(block)
    return ret.hexdigest()
def write_json(path,d):
    tmp=path.with_suffix('.tmp')
    tmp.write_text(json.dumps(d,indent=2,sort_keys=True)+'\n')
    tmp.replace(path)
def inputs():
    p=Path('production')
    for file in sorted(p.iterdir()):
        if file.suffix in {'.inc','.metal','.hpp','.h'} or file.name in {'render.mm','render.sh'}:
            yield file
    yield RENDER
    yield AUDIO
    yield from sorted(Path('build').glob('*.tex'))
    yield from sorted(Path('build').glob('*.vol'))
    for tag in ('ket','syfon','seraph'):
        yield Path('build',tag+'.sdf')
    yield from sorted(Path('build/plates').glob('*.yuv'))
    yield from sorted(Path('build/plates').glob('*.txt'))
    yield from sorted(Path('build/feeds').glob('*.rgba'))
def manifest():
    return {str(p):[p.stat().st_size,p.stat().st_mtime_ns] for p in inputs()}
def match(a,b):
    require(a.keys()==b.keys(),'File inventory has changed')
    differences=[p for p in a if a[p]!=b[p]]
    require(not differences,'Inputs changed on disk: '+', '.join(differences))
def require(ok,msg):
    if not ok:raise RuntimeError(str(msg))
def seal():
    path=ROOT/'manifest.json'
    if path.exists():
        d=json.loads(path.read_text())
        require(d['parameters']==PARAMS,'Render settings changed')
        # Accept a rebuild of an identical input, never an unreviewed change.
        snap=manifest()
        if snap!=d['stat']:match(d['sha256'],{key:digest(key) for key in snap})
    else:
        snap=manifest()
        sha={key:digest(key) for key in snap}
        match(snap,manifest())
        timeline=sp.check_output([RENDER,'--cuts-native'],text=True)
        require(int(timeline.splitlines()[-1].split()[1])==SPANS[-1],'Frame count changed')
        write_json(path,dict(sha256=sha,parameters=PARAMS,stat=snap,timeline=timeline))
        print('Sealed',len(snap),'files',flush=True)
    return snap
def packets(path):
    return json.loads(sp.check_output(['ffprobe','-v','error','-select_streams','v:0',
        '-show_streams','-show_packets','-show_entries',
        'packet=pts,dts,duration,flags,size:stream=width,height,codec_name,profile,pix_fmt,start_pts,nb_frames,avg_frame_rate,time_base',
        '-of','json',path]))
def video_checks(path,n):
    info=packets(path)
    stream=info['streams'][0]
    for key,value in dict(width=PARAMS['width'],height=PARAMS['height'],codec_name='prores',
        profile='HQ',pix_fmt='yuv422p10le',start_pts=0,nb_frames=str(n),
        avg_frame_rate='30000/1001',time_base='1/30000').items():
        require(stream.get(key)==value,(path,stream,key,value))
    require(len(info['packets'])==n,(path,'packet count',len(info['packets']),n))
    for k,sample in enumerate(info['packets']):
        require(sample['pts']==sample['dts']==1001*k and sample['duration']==1001 and
                'K' in sample['flags'] and int(sample['size'])>0,(path,k,sample))
    color=json.loads(sp.check_output(['ffprobe','-v','error','-select_streams','v:0',
        '-read_intervals','%+#1','-show_entries','frame=color_range,color_primaries,color_space,color_transfer',
        '-of','json',path]))['frames'][0]
    require(all(color[x]=='bt709' for x in ['color_primaries','color_space','color_transfer']) and
            color['color_range']=='tv',(path,color))
def part(a,b):
    return ROOT/f'{a:05}-{b:05}.mov'
def spans():
    return zip(SPANS,SPANS[1:])
def verify(path,a,b,adopt):
    side=path.with_suffix('.json')
    if side.exists():
        saved=json.loads(side.read_text())
        require(saved['sha256']==digest(path),(path,'checksum'))
        require((saved['start'],saved['end'])==(a,b),'Unexpected span')
        require(saved['manifest']==digest(ROOT/'manifest.json'),'Master changed')
    else:
        require(adopt,(path,'no seal, check provenance before adoption'))
        video_checks(path,b-a)
        write_json(side,dict(sha256=digest(path),start=a,end=b,manifest=digest(ROOT/'manifest.json')))
    return path
def render(adopt,first,stop):
    snapshot=seal()
    for a,b in spans():
        if b<=first or a>=stop:continue
        path=part(a,b)
        if path.exists():
            verify(path,a,b,adopt)
            print('Verified',path,flush=True)
            continue
        require(shutil.disk_usage(ROOT).free>12*1024**3,'Insufficient workspace')
        match(snapshot,manifest())
        work=path.with_name(path.stem+'.partial.mov')
        cmd=['./production/render.sh',str(PARAMS['width']),str(PARAMS['height']),str(PARAMS['samples']),
              str(a),str(b),str(work),'0',PARAMS['shutter'],str(PARAMS['shadow']),PARAMS['cadence']]
        print(time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),'Render',work,flush=True)
        t=time.monotonic()
        sp.run(cmd,check=True,env=dict(os.environ,RANGE_CLOCK='native',AUTHORED_CUT='1'))
        match(snapshot,manifest())
        video_checks(work,b-a)
        work.replace(path)
        verify(path,a,b,True)
        print('Saved',path,'%.2f s'%(time.monotonic()-t),flush=True)
def join(out):
    seal()
    paths=[verify(part(a,b),a,b,False) for a,b in spans()]
    listing=ROOT/'concat.ffconcat'
    listing.write_text('ffconcat version 1.0\n'+''.join("file '"+p.name+"'\n" for p in paths))
    temp=out.with_suffix('.partial.mov')
    require(not out.exists(),('Output already exists',out))
    sp.run(['ffmpeg','-nostdin','-v','error','-xerror','-y','-f','concat','-safe','1','-i',listing,
            '-i',AUDIO,'-map','0:v:0','-map','1:a:0','-c:v','copy',
            '-bsf:v','setts=pts=N*1001:dts=N*1001:duration=1001:time_base=1/30000',
            '-video_track_timescale','30000','-color_range','tv','-color_primaries','bt709',
            '-color_trc','bt709','-colorspace','bt709','-movflags','+write_colr',
            '-c:a','pcm_s24le','-ar','48000','-metadata','title=The Battle of Earth',temp],check=True)
    video_checks(temp,SPANS[-1])
    audio=json.loads(sp.check_output(['ffprobe','-v','error','-select_streams','a:0',
                '-show_entries','stream=codec_name,sample_rate,channels,start_pts,duration_ts,time_base',
                '-of','json',temp]))['streams'][0]
    require(audio==dict(codec_name='pcm_s24le',sample_rate='48000',channels=2,start_pts=0,
             duration_ts=(SPANS[-1]*8008+2)//5,time_base='1/48000'),audio)
    temp.replace(out)
    print('Master assembled:',out,flush=True)
if __name__=='__main__':
    arg=argparse.ArgumentParser(description=__doc__)
    arg.add_argument('--root',type=Path,default=ROOT)
    arg.add_argument('--adopt-checked',action='store_true',help='Seal verified spans from this renderer')
    arg.add_argument('--start',type=int,default=0)
    arg.add_argument('--end',type=int,default=SPANS[-1])
    mode=arg.add_mutually_exclusive_group()
    mode.add_argument('--inspect',action='store_true')
    mode.add_argument('--join',type=Path)
    args=arg.parse_args()
    ROOT=args.root
    if args.inspect:
        saved=[b-a for a,b in spans() if part(a,b).with_suffix('.json').exists()]
        print('%s of %s native frames in %s verified spans'%(sum(saved),SPANS[-1],len(saved)))
    else:
        ROOT.mkdir(parents=True,exist_ok=True)
        if args.join:join(args.join)
        else:render(args.adopt_checked,args.start,args.end)
