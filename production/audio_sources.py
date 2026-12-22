"""Reproducible decoding of the three supplied soundtracks in listening order."""
import subprocess as sp
from pathlib import Path
reels=['Halo Space Battle.mp4','02_Cairo_1080p.mp4','03_Cairo_Closing_1080p.mp4']
def decode(source,name,filters):
    dst=Path('build')/(name+'.wav')
    if not dst.exists() or dst.stat().st_mtime<Path(source).stat().st_mtime:
        sp.run(['ffmpeg','-v','error','-nostdin','-y','-i',source,'-vn',*filters,'-c:a','pcm_s24le',str(dst)],check=True)
def prepare():
    Path('build').mkdir(exist_ok=True)
    decode(reels[0],'original',['-ar','48000'])
    for i,source in enumerate(reels[1:],start=2):
        decode(source,f'{i:02d}-stereo',['-ar','48000','-ac','2'])
        decode(source,f'{i:02d}-dialogue',['-af','pan=mono|c0=FC','-ar','48000'])
if __name__=='__main__':prepare()
