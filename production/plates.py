"""Conform selected frames from the supplied cinematics, with no intermediate codec."""
from pathlib import Path
import subprocess as sp
import os,sys
ranges=sp.check_output(["./build/render","--plates"],text=True)
work=Path("build/plates")
work.mkdir(exist_ok=True)
targets={2:'02_Cairo_1080p.mp4',3:'03_Cairo_Closing_1080p.mp4'}
# Stored as limited-range BT.709 4:2:0 with the original chroma samples.
for reel,name in targets.items():
    cap=6660 if reel==2 else 5194
    wanted=set()
    for s in ranges.splitlines():
        _,_,no,start,end=map(int,s.split())
        if no==reel:wanted.update(range(max(0,start-3),min(end+4,cap)))
    length=1920*804*3//2
    if not wanted:continue
    if "--all" in sys.argv:wanted=set(range(min(wanted),cap))
    output=work/f"{reel}.yuv"
    index=work/f"{reel}.txt"
    if index.exists() and output.exists():
        keys=set(map(int,index.read_text().split()))
        if output.stat().st_size==len(keys)*length and wanted.issubset(keys) and output.stat().st_mtime_ns>Path(name).stat().st_mtime_ns:continue
    print(name,len(wanted),"frames",flush=True)
    proc=sp.Popen(['ffmpeg','-loglevel','error','-i',name,'-vf','crop=1920:804:0:138','-pix_fmt','yuv420p','-fps_mode','passthrough','-f','rawvideo','-'],stdout=sp.PIPE)
    tmp=work/f'{reel}.partial'
    count=0
    with tmp.open('wb') as outputfile:
        for frame in range(cap):
            raw=proc.stdout.read(length)
            if len(raw)!=length:raise ValueError(f'Frame {frame} missing from {name}')
            if frame in wanted:
                outputfile.write(raw);count+=1
    if proc.wait()!=0 or count!=len(wanted):raise ValueError('Frame export failed')
    tmp.replace(output)
    index.write_text(''.join(f'{i}\n' for i in sorted(wanted)))
    print(output,output.stat().st_size,flush=True)
