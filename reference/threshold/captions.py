"""Verify the upload sidecars against the delivery timebase. Run from project root."""
from pathlib import Path
import re,json,subprocess as sp
root=Path('film')
sub=root/'28-The-Battle-of-Earth.en.srt'
draft=root/'28-YouTube-draft.txt'
n=9527
dur=n*1001/30
def ms(t):
    a,b,c,d=map(int,re.split('[:,]',t))
    return 3600000*a+60000*b+1000*c+d
cues=[]
for k,src in enumerate(sub.read_text(encoding='utf-8').strip().split('\n\n'),1):
    idx,timing,*lines=src.splitlines()
    assert k==int(idx) and len(lines) in (1,2,3) and all(lines)
    a,b=map(ms,timing.split(' --> '))
    assert 0<=a<b<=dur and (not cues or a>=cues[-1][1])
    cues.append((a,b," ".join(lines)))
pkts=json.loads(sp.check_output(['ffprobe','-v','error','-show_packets','-of','json',str(sub)]))['packets']
assert len(cues)==len(pkts)
for p,(a,b,_) in zip(pkts,cues):
    assert p['pts']==a and p['duration']==b-a
print(len(cues),'SubRip cues. UTF-8, sequential, no overlaps. FFprobe start and duration match each cue.')
for f,words in [(5643,'Just one question.'),(5705,'What if you miss?'),(5768,"I won't."),(8183,'heavy clang')]:
    cue,=[(a,b,txt) for a,b,txt in cues if a<=f*1001/30<=b and words in txt]
    print('Frame',f,round(f*1001/30000,3),cue)
chapters=[(60*int(m)+int(s),name) for m,s,name in re.findall(r'^(\d\d):(\d\d) (.+)$',draft.read_text(encoding='utf-8'),re.M)]
assert len(chapters)==12 and chapters[0][0]==0
intervals=[b-a for (a,_),(b,_) in zip(chapters,chapters[1:]+[(dur/1000,"")])]
assert min(intervals)>=10
print(len(chapters),'chapter markers. First at zero, all ordered, shortest',min(intervals),'seconds.')
for a,name in chapters:print(f'{a//60}:{a%60:02d}    {round(a*30000/1001):4}   {name}')
