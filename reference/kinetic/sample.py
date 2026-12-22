"""Read completed intraframe samples during the render. Never open the source for writing."""
from pathlib import Path
import hashlib,json,struct,sys,subprocess as sp
from conform import m,final,previous
here=Path("build/kinetic/inspection")
here.mkdir(parents=True,exist_ok=True)
def payloads(path):
    size=path.stat().st_size
    with path.open("rb") as file:
        assert file.read(36)[32:]==b'mdat'
        while file.tell()+8<=size:
            header=file.read(8)
            n,codec=struct.unpack('>I4s',header)
            if codec!=b'icpf' or n<10 or file.tell()+n-8>size:break
            data=header+file.read(n-8)
            assert len(data)==n
            yield data
def inspect(lo,hi,frames):
    def file(root):
        x=root/f'{lo:05}-{hi:05}.mov'
        return x if x.exists() else x.with_suffix('.partial.mov')
    old,new=file(previous),file(final)
    oldPackets=json.loads(sp.check_output(['ffprobe','-v','error','-select_streams','v:0',
        '-show_packets','-show_entries','packet=pos,size','-of','json',old]))['packets']
    assert len(oldPackets)==hi-lo
    with old.open('rb') as source:
        for f,blob in enumerate(payloads(new),lo):
            if f not in frames: continue
            pos=oldPackets[f-lo]
            source.seek(int(pos['pos']))
            before=source.read(int(pos['size']))
            print(f,'identical' if before==blob else 'different','%d / %d bytes'%(len(before),len(blob)),flush=True)
            for edition,raw in [(28,before),(29,blob)]:
                sample=here/f'{edition}-{f}.icpf'
                sample.write_bytes(raw)
                sp.run(['ffmpeg','-loglevel','error','-xerror','-nostdin','-y','-f','image2','-pattern_type','none',
                        '-c:v','prores','-i',sample,'-vf','scale=1280:536:flags=area:in_color_matrix=bt709:in_range=tv',
                        '-frames:v','1','-update','1',sample.with_suffix('.png')],check=True)
            if f==max(frames):break
if __name__=='__main__':
    frames=list(map(int,sys.argv[1:]))
    for a,b in m.spans():
        picked=[x for x in frames if a<=x<b]
        if picked:inspect(a,b,picked)
