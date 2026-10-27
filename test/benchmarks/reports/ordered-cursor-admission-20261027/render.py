"""Render native observation traces through the repository visualization tool."""
from pathlib import Path
import csv
import json
import math
import shutil
import subprocess
import sys
import tempfile
import zipfile
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap

folder = Path(__file__).resolve().parent
root = folder.parents[3]
with zipfile.ZipFile(folder / 'evidence.zip') as z:
    before = [json.loads(x) for x in z.read('observers-linux/reference.jsonl').decode().splitlines()]
    after = [json.loads(x) for x in z.read('observers-linux/candidate.jsonl').decode().splitlines()]
    wide = [json.loads(x) for x in z.read('observers-linux/wide-window.jsonl').decode().splitlines()]
with tempfile.TemporaryDirectory(prefix='rgn-cursor-visual-') as temporary:
    output = Path(temporary)
    with (output / 'observations.csv').open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=['curve', 'x', 'y', 'z', 'length'])
        writer.writeheader()
        for name, rows in [('builtin', before), ('host', after)]:
            points = [(r['x'], r['y'], 0) for r in rows if not r['returning']]
            length = sum(math.dist(a, b) for a, b in zip(points, points[1:]))
            for x, y, z in points:
                writer.writerow(dict(curve=name, x=x, y=y, z=z, length=length))
    subprocess.run([sys.executable, str(root / 'tools/visualization/render_trajectory_comparison.py'),
                    '--input', str(output / 'observations.csv'), '--output', str(output / 'observations.png'),
                    '--configuration', 'Observations natives autoritaires ; pas de simulation physique',
                    '--builtin-label', 'Avant', '--host-label', 'Apres',
                    '--title', 'Croisement : observations identiques'], check=True)
    scales = [.125, .5, 1, 4]
    reaches = [.25, .5, 2, 8]
    values = [[next(r['premature_arrival'] for r in wide if r['scale'] == s and r['look_ahead'] == reach)
               for reach in reaches] for s in scales]
    fig, ax = plt.subplots(figsize=(7, 4.5), layout='constrained')
    ax.imshow(values, vmin=0, vmax=1, cmap=ListedColormap(['#087e8b', '#c66c33']), aspect='auto')
    for y in range(4):
        for x in range(4):
            ax.text(x, y, 'Arrivee' if values[y][x] else 'Continue', ha='center', va='center', color='white')
    ax.set(xticks=range(4), xticklabels=reaches, yticks=range(4), yticklabels=scales,
           xlabel='Look-ahead utilisateur', ylabel='Echelle de la boucle',
           title='Premier appel : 6 arrivees prematurees / 16')
    fig.savefig(output / 'wide-window.png', dpi=150)
    plt.close(fig)
    for name in ('observations.png', 'wide-window.png'):
        shutil.copy2(output / name, folder / name)
