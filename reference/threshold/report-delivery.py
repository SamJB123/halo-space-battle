"""Check the suite ledger and the binary telemetry used by the two strict path checks."""
import sys,hashlib
from pathlib import Path
sys.path.insert(0,'build/threshold/lift/production')
import checks
r=Path('reference/threshold/final-checks')
a=[line.split('\t') for line in (r/'summary.tsv').read_text().splitlines()[1:]]
assert [v[0] for v in a]==checks.TESTS
for k,v,t in a:
    assert v=='0' and float(t)>0
    z=r/(Path(k.split()[0]).stem+'.txt')
    if k=='kinematics':z=Path('build/threshold/lift/build/actors.f32')
    assert z.is_file() and z.stat().st_size,z
    print(f"{k}  {v}  {z.stat().st_size}  {hashlib.sha256(z.read_bytes()).hexdigest()}  {z}")
print(len(a),'completed, all passed')
