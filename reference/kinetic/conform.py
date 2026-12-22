"""Assemble edition 29 from new 4K renders and verified edition 28 media.
Run from the workspace root with --carry, then --check after the last render.
Each span is half open. Nothing is written to the older master or its inputs.
"""
from pathlib import Path
import argparse,csv,json,subprocess as sp,sys
sys.path.insert(0,'production')
import master as m
if not __debug__:raise RuntimeError('Archive checks require assertions')
here=Path('reference/kinetic')
previous=Path('build/project31')
final=Path('build/project35')
ranges=((1729,2599),(5549,6463),(8053,8183))
def replace(a,b):
    decision=any(a>=f and b<=g for f,g in ranges)
    assert decision==any(a<g and b>f for f,g in ranges)
    return decision
def verify_sources():
    old=json.loads((previous/'manifest.json').read_text())
    new=json.loads((final/'manifest.json').read_text())
    assert old['timeline']==new['timeline']
    assert old['parameters']==new['parameters']==m.PARAMS
    assert m.digest('reference/threshold/delivery-manifest.json')==m.digest(previous/'manifest.json')
    assert m.digest(here/'delivery-manifest.json')==m.digest(final/'manifest.json')
    assert new['sha256'].keys()==old['sha256'].keys()|{'production/press.inc'}
    changed={k for k,s in new['sha256'].items() if old['sha256'].get(k)!=s}
    files=('airlock.hpp approach.hpp breach.hpp chamber.inc charge.inc common.h craft.hpp '
           'finish.metal freefall.hpp gantries.inc grapple.hpp invasion.hpp lockshot.hpp '
           'markvi.hpp payload.hpp press.inc shade.metal shots.hpp stage.hpp suitlight.inc transit.hpp')
    assert changed=={'build/render'}|{'production/'+f for f in files.split()},changed
    assert m.digest('build/mix.wav')==new['sha256']['build/mix.wav']==old['sha256']['build/mix.wav']
    # The two independent scene probes follow the real film clock. Submillimetre
    # differences in the arm solver and floating point roundoff are left in the
    # approved takes. For the two moved interior lamps also require that the
    # padded volume of the entire room is outside the lens for all 96 samples.
    frustum={}
    for r in csv.DictReader((here/'port-96.csv').open()):
        f=int(r['frame'])
        frustum[f]=int(r['seen'])
        if not replace(f,f+1):assert frustum[f]==0,(f,r)
    assert len(frustum)>2300
    for name in ['scope-0-9527-1.tsv','scope-1720-2603-96.tsv','scope-5455-8494-96.tsv']:
        for r in csv.DictReader((here/name).open(),delimiter='\t'):
            f=int(r['frame'])
            if replace(f,f+1):continue
            t=r['group']
            peak=float(r['peak'])
            if t=='lamps' and f in frustum:
                assert frustum[f]==0 and 0<=peak<2.31,(f,r)
            else:
                assert t in ('objects','effects','camera','lamps') and 0<=peak<.0002,(f,r)
    print('Verified clocks, exposure settings, sound, source changes and visibility bounds.',flush=True)
def main(carry):
    verify_sources()
    total=0
    out=[]
    for a,b in m.spans():
        if replace(a,b) and carry:continue
        if not replace(a,b):
            m.ROOT=previous
            src=m.verify(m.part(a,b),a,b,False)
        m.ROOT=final
        dst=m.part(a,b)
        if carry and not dst.exists():
            assert not replace(a,b)
            sp.run(['cp','-c','-p',src,dst],check=True)
        m.verify(dst,a,b,carry)
        tag='rendered' if replace(a,b) else 'copied'
        if (a,b)==(2340,2599):
            # Stop the new contact render on the editorial cut and retain
            # the contiguous withdrawal only after comparing every input.
            from verify_delivery import payload_hash
            tag='contact29+withdrawal28'
            record=json.loads(Path('build/kinetic/withdrawal/verified.json').read_text())
            table=here/'Withdrawal-packets.tsv'
            assert record['sha256']==m.digest(dst) and record['packet_record']==m.digest(table)
            assert record['original']==m.digest(previous/dst.name)
            with table.open() as ledger:
                rows=list(csv.DictReader(ledger,delimiter='\t'))
            assert [int(r['frame']) for r in rows]==list(range(a,b))
            assert [int(r['origin']) for r in rows]==[29]*158+[28]*101
            hashes=[bytes.fromhex(r['sha256']) for r in rows]
            assert hashes==list(payload_hash(dst))
            assert hashes[158:]==list(payload_hash(previous/dst.name))[158:]
        elif not replace(a,b):
            assert m.digest(dst)==m.digest(src),(dst,'packet mismatch')
        total+=b-a
        record=(a,b,tag,dst.name,m.digest(dst))
        print(*record[:4],flush=True)
        out.append(record)
    expected=sum(b-a for a,b in ranges)
    assert total==m.SPANS[-1]-(expected if carry else 0)
    report=here/('Carry.tsv' if carry else 'Spans.tsv')
    with report.open('w') as file:
        writer=csv.writer(file,delimiter='\t',lineterminator='\n')
        writer.writerow(('start','end','origin','name','sha256'))
        writer.writerows(out)
    print('Verified',total,'frames across',len(out),'spans.')
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    mode=parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--carry',action='store_true')
    mode.add_argument('--check',action='store_true')
    main(parser.parse_args().carry)

