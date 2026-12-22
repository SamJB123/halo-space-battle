"""Measure the committed launch, flight and camera using the production scene.
Run from the project root. The default build path uses the release source.
"""
from pathlib import Path
import sys,subprocess as sp,time
prod=Path(sys.argv[1]) if len(sys.argv)>1 else Path('production')
here=Path(__file__).parent
out=here/'take'
work=Path('build/kinetic/inspect')
out.mkdir(exist_ok=True);work.mkdir(exist_ok=True)
tests=[('handoff','Grip.txt',[]),('boarding/vector','Flight.csv',[4]),
       ('camera','Lens.csv',[16]),('track','Anatomy.csv',[8,5820,6202]),
       ('swing','Reach.txt',[5900,6200,16]),
       ('contact','Deck.txt',[5900,6063,4]),('contact','Catch.txt',[6063,6192,48])]
built=set()
failed=[]
for test,name,args in tests:
    print('Start',test,name,flush=True)
    obj=work/Path(test).name
    if test not in built:
        sp.run(['clang++','-std=c++20','-O3','-I'+str(prod),here/(test+'.cpp'),'-o',obj],check=True)
        built.add(test)
    with (out/name).open('w') as file:
        r=sp.run([obj,*map(str,args)],stdout=file,stderr=sp.STDOUT)
    if r.returncode:failed.append(name)
    print('Finished',name,r.returncode,flush=True)
if failed:sys.exit('Review '+', '.join(failed))

