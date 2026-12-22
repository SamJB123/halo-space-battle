"""Build the camera-independent continuity tools and check this cut on macOS.

Run from the project root with .venv/bin/python production/checks.py DESTINATION.
The checks write temporary telemetry under build/. Do not run two suites together.
The instrumented scene is a separate executable and leaves the render untouched.
Review the detailed reports as well as the exit status in summary.tsv.
"""
import argparse
from pathlib import Path
import subprocess as sp
import sys
import time

TESTS = [
    'kinematics', 'detailcheck.py --strict', 'pathcheck.py --strict',
    'tracecheck', 'throughcheck 120', 'envelopecheck', 'flightplancheck 14.96 289.49 60',
    'sortiecheck 120', 'formationcheck 90', 'wingcheck 96 283.28',
    'trackcheck 120', 'launchcheck 120', 'continuity', 'flakcheck',
    'transfercheck 240', 'cutcheck 480', 'baycheck 120', 'flightcheck', 'outboundcheck',
    'shuttercheck', 'posecheck', 'breakupcheck', 'suitcheck full 9', 'payloadcheck', 'thresholdcheck',
    'thrustcheck', 'landingcheck 600', 'gantrycheck', 'streetscheck 90',
    'scorecheck.py --conform',
]

def suite(dest,only):
    bin=Path('build/checks')
    bin.mkdir(parents=True,exist_ok=True)
    dest.mkdir(parents=True,exist_ok=True)
    valid={Path(test.split()[0]).stem for test in TESTS}
    missing=only-valid
    if missing:
        raise ValueError(f'Unknown tests: {missing}')
    failed=[]
    index=dest/('selection.tsv' if only else 'summary.tsv')
    with index.open('w') as status:
        print('test\tstatus\tseconds',file=status,flush=True)
        for spec in TESTS:
            test,*args=spec.split()
            name=Path(test).stem
            if only and name not in only:continue
            start=time.monotonic()
            print('Starting',spec,flush=True)
            with (dest/(name+'.txt')).open('w') as log:
                if test.endswith('.py'):
                    cmds=[[sys.executable,Path('production')/test,*args]]
                else:
                    cmds=[['clang++','-std=c++20','-O3','production/'+name+'.cpp','-o',bin/name],
                          [bin/name,*args]]
                for cmd in cmds:
                    r=sp.run(cmd,stdout=log,stderr=sp.STDOUT)
                    if r.returncode:
                        failed.append(test)
                        break
            report=f'{spec}\t{r.returncode}\t{time.monotonic()-start:.2f}'
            print(report,flush=True)
            print(report,file=status,flush=True)
    if failed:raise SystemExit('Review '+', '.join(failed))
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('destination',type=Path)
    ap.add_argument('only',nargs='*')
    args=ap.parse_args()
    suite(args.destination,set(args.only))


