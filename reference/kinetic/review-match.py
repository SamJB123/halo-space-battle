"""Check the two handoffs from preview to 4K review to delivered film.

Run from the project root. Use 'boarding' or 'launch' for a quick comparison
against the short clips. Use '4K' or 'HD' to compare the finished movies with
both clips and audit the full decode scan. Tests use presentation order.
"""
from pathlib import Path
import argparse
import csv
import json
import subprocess as sp
import sys
import numpy as np

sys.path.insert(0, 'production')
import comparecut
from verify_delivery import ensure

folder = Path('reference/kinetic')
reviews = {
    'boarding': (1820, 2464, Path('build/kinetic/The-Boarding-d.mp4'), Path('film/29b-The-Boarding.mp4')),
    'launch': (5800, 6178, Path('build/kinetic/Out-the-Door-sf.mp4'), Path('film/29a-The-Catch.mp4')),
}

def decoded(file, start, count):
    # Seek just before the first centre time. Both review and feature start at PTS 0.
    cmd = ['ffmpeg', '-v', 'error', '-nostdin', '-xerror', '-threads', '4',
           '-filter_threads', '2', '-ss', f'{max(0, start-0.01)*1001/30000:.8f}', '-i', str(file),
           '-map', '0:v:0', '-frames:v', str(count), '-an', '-sn',
           '-vf', 'scale=432:180:flags=area:in_range=tv:out_range=tv,format=yuv420p,extractplanes=y',
           '-fps_mode', 'passthrough', '-f', 'rawvideo', '-']
    return np.frombuffer(sp.check_output(cmd), np.uint8).reshape(count, 432*180)

def compare(shot, kind):
    lo, hi, preview, clip = reviews[shot]
    count = hi-lo
    if kind == 'preview':
        basis, target, start = preview, clip, 0
    else:
        basis, target, start = clip, Path(f'film/29-The-Battle-of-Earth-{kind}.mp4'), lo
    ref = np.stack(list(comparecut.pictures(basis, count))).astype(np.int16)
    test = decoded(target, start, count)
    rows = []
    for i, y in enumerate(test):
        a, b = max(0, i-2), min(i+3, count)
        d = np.abs(ref[a:b]-y).mean(axis=1)
        centre = d[i-a]
        best = np.argmin(d)
        rows.append((lo+i, centre, best+a-i, centre-d[best]))
    errors = np.array(rows)
    print(f'{shot} frames {lo} through {hi-1}, {count} in total. {target} against {basis}.', flush=True)
    print('Mean absolute luma difference per image at 432 x 180, median, 99th percentile and peak',
          np.round(np.percentile(errors[:,1], [50,99,100]), 4))
    print('Frames closer to a neighbour', int(np.count_nonzero(errors[:,3] > 0)),
          'largest improvement', round(errors[:,3].max(), 4))
    with (folder/f'Match-{kind}-{shot}.csv').open('w') as f:
        out = csv.writer(f, lineterminator='\n')
        out.writerow(['frame','mean_abs_luma','best_offset','improvement'])
        out.writerows((i, f'{diff:.5f}', shift, f'{gain:.5f}') for i,diff,shift,gain in rows)
    ensure(np.max(errors[:,3]) < .25, ('Inspect neighbouring frames', errors[errors[:,3] >= .25][:10]))
    ensure(np.max(errors[:,1]) < (6 if kind == 'preview' else 3), ('Unexpected composition', errors[np.argmax(errors[:,1])]))

def audit(kind):
    def stats(n):
        table = np.loadtxt(f'build/{n}-The-Battle-of-Earth-{kind}-qc.csv', delimiter=',')
        ensure(table.shape == (9527,5) and np.array_equal(table[:,0], np.arange(9527)), 'Decode incomplete')
        return table
    previous, current = stats(28), stats(29)
    changed = np.zeros(len(current), dtype=bool)
    if kind == 'ProRes':
        spans = [(1729,2498),(5549,6463),(8053,8183)]
    else:
        spans = json.loads((folder/f'Packets-{kind}.json').read_text())['inserts']
    for a,b in spans:
        changed[a:b] = True
    # A delta measures two consecutive frames. A cut falls on the new frame.
    outside = ~(changed | np.r_[False,changed[:-1]])
    ensure(np.array_equal(previous[outside], current[outside]), 'Decode differs outside re-encoded groups')
    print(kind, int(outside.sum()), 'unmodified frame pairs or opening samples matched the earlier scan.')
    action = current[1731:9330]
    black = int(np.count_nonzero(action[:,3] < 8))
    static = int(np.count_nonzero(action[:,4] < .0001))
    print('Main animation, frames 1731 through 9329. Black frames', black, 'identical pairs', static)
    ensure(black == static == 0, 'Inspect black or static frames in action')
    for a,b in spans:
        print(f'{a} to {b-1}. Picture change at first frame {current[a,4]:.3f} and after last {current[b,4]:.3f}')
    print('Checked', len(current), 'positions in presentation order.')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=['boarding', 'launch', '4K', 'HD', 'ProRes'])
    mode = parser.parse_args().mode
    if mode in reviews:
        compare(mode, 'preview')
    else:
        audit(mode)
        if mode != 'ProRes':
            for shot in reviews:
                compare(shot,mode)

