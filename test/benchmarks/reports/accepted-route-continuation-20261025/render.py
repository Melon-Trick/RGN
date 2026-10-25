"""Draw retained native Lab measurements, including the unresolved perturbation."""
import argparse
import json
from pathlib import Path
import zipfile
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import numpy as np

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--old-archive', type=Path, required=True)
parser.add_argument('--current', type=Path, required=True)
parser.add_argument('--perturbed', type=Path, required=True)
parser.add_argument('--bound', type=Path, required=True)
parser.add_argument('--output', type=Path, required=True)
parser.add_argument('--configuration', required=True)
args = parser.parse_args()
old = zipfile.ZipFile(args.old_archive)
scenes = ('megalabyrinth', 'narrow-tunnel', 'procedural-hills')
names = ('Labyrinthe', 'Tunnel', 'Collines')
prefix = 'contracts/windows/artifacts/'
current = args.current / 'artifacts'
read = lambda p: json.loads(p.read_text(encoding='utf-8'))
before = [json.loads(old.read(prefix + 'rgn.lab-' + scene + '/summary.json')) for scene in scenes]
after = [read(current / ('rgn.lab-' + scene) / 'summary.json') for scene in scenes]
assert all(s['passed'] for s in after)
ratios = [[s['metrics']['minimum_observed_clearance'] / s['expectations']['minimum_observed_clearance'] for s in series] for series in (before, after)]
fig, axes = plt.subplots(2, 2, figsize=(11, 7), constrained_layout=True)
ax = axes[0, 0]
for i, (values, label, color) in enumerate(zip(ratios, ('main 8c05', 'Prototype'), ('#ba5748', '#218b76'))):
    ax.bar(np.arange(3) + (i - .5) * .34, values, width=.34, label=label, color=color)
ax.axhline(1, color='#283848', ls='--', label='Seuil demandé')
ax.set(xticks=range(3), xticklabels=names, ylabel='Clearance minimale / seuil', title='Trois contrats nominaux')
ax.grid(axis='y', alpha=.15)
ax.legend(fontsize=8)

ax = axes[0, 1]
for raw, label, color in ((old.read(prefix + 'rgn.lab-procedural-hills/frames.ndjson').decode(), 'main 8c05', '#ba5748'),
                          ((current / 'rgn.lab-procedural-hills/frames.ndjson').read_text(), 'Prototype', '#218b76')):
    frames = [json.loads(line) for line in raw.splitlines()]
    ax.plot([f['position']['x'] for f in frames], [f['position']['y'] for f in frames], label=label, color=color)
ax.set(title='Collines : positions physiques', xlabel='X (m)', ylabel='Y (m)')
ax.set_aspect('equal', adjustable='box')
ax.grid(alpha=.15)
ax.legend(fontsize=8)

frames = [json.loads(line) for line in (args.perturbed / 'frames.ndjson').read_text().splitlines()]
summary = read(args.perturbed / 'summary.json')
assert not summary['passed'] and 'no valid command' in summary['failure']
bound = read(args.bound)['bound']
ax = axes[1, 0]
ax.plot([f['simulation_time'] for f in frames], [f['clearance'] for f in frames], color='#346fa0', label='Clearance Volume')
ax.axhline(bound['required_radius'], color='#ba5748', ls='--', label='Rayon requis')
ax.set(title='Interception : vitesse ×1,1, refus conservé', xlabel='Temps observé (s)', ylabel='Distance (m)')
ax.grid(alpha=.15)
ax.legend(fontsize=8)
ax = axes[1, 1]
values = [bound['coast_clearance'], bound['maximum_endpoint_clearance'], bound['required_radius']]
ax.barh(['Inertie', 'Borne généreuse', 'Rayon requis'], values, color=['#7c8fa1', '#ba5748', '#218b76'])
for i, value in enumerate(values):
    ax.text(value + .003, i, f'{value:.3f} m', va='center', fontsize=9)
ax.set(xlim=(0, .5), title='État capturé : pas suivant irréalisable', xlabel='Clearance à l’extrémité (m)')
ax.grid(axis='x', alpha=.15)
fig.suptitle('Continuer le mouvement admis et observer la physique')
fig.supxlabel(args.configuration + '\nDonnées C++/Jolt ; mêmes unités par graphe ; tracés XY à échelle égale.\nLa borne ne démontre pas l’impossibilité de la scène ni celle d’une réaction plus précoce.', fontsize=9)
args.output.parent.mkdir(parents=True, exist_ok=True)
fig.savefig(args.output, dpi=150)
plt.close(fig)
