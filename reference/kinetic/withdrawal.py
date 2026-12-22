"""Conform just the completed boarding shot up to the editorial cut at 2498.
Preserve the preceding release's independent ProRes packets for the unchanged
withdrawal. Copying never requantises a frame. That cut starts on a keyframe.
"""
from pathlib import Path
import hashlib, itertools, sys, subprocess as sp, json, csv, os
from conform import final,previous,verify_sources,m
from sample import payloads
from verify_delivery import payload_hash
if not __debug__:raise RuntimeError('Use assertions for the packet audit')
ab=2340,2599
first,last=ab
cut=2498
ref=Path('reference/kinetic')
work=Path('build/kinetic/withdrawal')
work.mkdir(exist_ok=True)
name='02340-02599'
movie=work/'assembled.mov'
mid=final/(name+'.partial.mov')
led=ref/'Withdrawal-packets.tsv'
def safe():
    verify_sources()
    table=ref/'scope-1720-2603-96.tsv'
    assert 'Compared 883 frames at 96 shutter samples' in Path('build/kinetic/scope-boarding.log').read_text()
    # This table only records changed primary data. Check all the
    # 101 x 96 samples in the shared withdrawal, and the cut clock.
    frames=set()
    for r in csv.DictReader(table.open(),delimiter='\t'):
        f=int(r['frame'])
        if f>=cut and f<last:raise ValueError(r)
        frames.add(f)
    assert max(frames)==2488 and 2393 in frames
    m.ROOT=previous
    origin=m.verify(m.part(*ab),*ab,False)
    lines=(ref/'Withdrawal-28.txt').read_text()
    assert lines==(ref/'Withdrawal-29.txt').read_text() and len(lines.splitlines())>=20
    print('All',len(lines.splitlines()),'mesh digests match at 96 samples per frame. Last changed input',max(frames),flush=True)
    assert '2498\t2599\tWithdrawal' in Path('reference/threshold/timeline.tsv').read_text()
    m.ROOT=final
    manifest=json.loads((final/'manifest.json').read_text())
    assert 'Render ../../project35/02340-02599.partial.mov' in Path('build/kinetic/gpu35tick.txt').read_text()
    for f,h in manifest['sha256'].items():
        if f.startswith('production/') or f=='build/render':
            assert m.digest(Path('build/kinetic/brace')/f)==h,f
    return origin
def packet_hash(p):return hashlib.sha256(p).digest()
def assemble(test=False):
    old=safe()
    c=cut if not test else 2406
    folder=work/('trial' if test else 'locked')
    folder.mkdir(exist_ok=True)
    hashes=[]
    def emit(f,block):
        assert f-first==len(hashes)
        assert int.from_bytes(block[:4],'big')==len(block)
        assert block[4:8]==b'icpf' and block[16:20]==b'\x0f\x00\x06\x48'
        hashes.append(packet_hash(block))
        (folder/f'{f:04d}.icpf').write_bytes(block)
    for f,body in enumerate(itertools.islice(payloads(mid),c-first),first):emit(f,body)
    assert len(hashes)==c-first,(len(hashes),c-first,'pending')
    old_hashes=list(payload_hash(old))
    entries=m.packets(old)['packets']
    idx=json.loads(sp.check_output(['ffprobe','-v','error','-select_streams','v','-show_packets','-show_entries','packet=pos,size','-of','json',old]))['packets']
    assert len(entries)==len(idx)==len(old_hashes)==last-first
    with old.open('rb') as s:
        for f in range(c,last):
            j=f-first
            s.seek(int(idx[j]['pos']))
            emit(f,s.read(int(idx[j]['size'])))
            assert hashes[-1]==old_hashes[j]
    dest=work/'trial.mov' if test else movie
    sp.run(['ffmpeg','-v','error','-xerror','-nostdin','-y','-f','image2','-framerate','30000/1001','-start_number',str(first),'-c:v','prores','-i',folder/'%04d.icpf',
            '-frames:v',str(last-first),'-map','0:v','-an','-c:v','copy','-tag:v','apch',
            '-video_track_timescale','30000','-color_range','tv','-color_primaries','bt709',
            '-color_trc','bt709','-colorspace','bt709','-movflags','+write_colr',dest],check=True)
    m.video_checks(dest,last-first)
    assert list(payload_hash(dest))==hashes
    assert len(hashes)==last-first
    sp.run(['ffmpeg','-v','error','-xerror','-nostdin','-threads','3','-i',dest,'-map','0:v','-f','null','-'],check=True)
    print('Verified and decoded all',len(hashes),'ProRes packets with original timestamps and colour.',flush=True)
    if test:return
    led.write_text('frame\torigin\tsha256\n'+''.join(f'{f}\t{29 if f<cut else 28}\t{h.hex()}\n' for f,h in enumerate(hashes,first)))
    m.write_json(work/'verified.json',dict(sha256=m.digest(dest),start=first,cut=cut,end=last,packet_record=m.digest(led),original=m.digest(old)))
def install():
    old=safe()
    dst=final/(name+'.mov')
    assert not dst.exists() and not dst.with_suffix('.json').exists()
    checked=json.loads((work/'verified.json').read_text())
    assert checked['original']==m.digest(old) and checked['sha256']==m.digest(movie)
    assert checked['packet_record']==m.digest(led)
    hashes=[packet_hash(data) for data in itertools.islice(payloads(mid),cut-first)]
    assert len(hashes)==cut-first
    hashes.extend(list(payload_hash(old))[cut-first:])
    assert list(payload_hash(movie))==hashes
    hold=work/'contact-source.mov'
    assert not hold.exists()
    mid.rename(hold)
    movie.rename(dst)
    m.verify(dst,*ab,True)
    assert checked['sha256']==m.digest(dst)
    print('Sealed',dst,'with the first 158 new and the final 101 original frames.',flush=True)
if __name__=='__main__':
    command=sys.argv[1]
    if command=='trial':assemble(True)
    elif command=='assemble':assemble()
    elif command=='install':install()
    else:raise ValueError(command)

