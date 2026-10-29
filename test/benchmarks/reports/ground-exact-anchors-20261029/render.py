"""Plot retained actual host observations, not predicted motion."""
import csv
import io
import json
from pathlib import Path
import tarfile

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle

p = Path(__file__).resolve().parent
q = json.loads((p / 'qualification.json').read_text())
fig, axes = plt.subplots(1, 2, figsize=(11, 4.5), sharex=True, sharey=True)
with tarfile.open(p / '../ground-physical-preparation-20261029/evidence.tar.xz') as old, \
        tarfile.open(p / 'evidence.tar.xz') as new:
    for ax, mode, title in zip(axes, ['7', '8'], ['Polyligne coordonnée', 'Polyligne gradient']):
        name = 'owner/windows-mode-' + mode + '/0.500000-0-1-1.csv'
        for archive, label, color, style in [(old, 'Avant : retour refusé', '#d95f02', '--'),
                                             (new, 'Après : arrivée au repos', '#1b7892', '-')]:
            rows = [x for x in csv.DictReader(io.StringIO(archive.extractfile(name).read().decode())) if x['leg'] == '1']
            ax.plot([float(x['px'])/.5 for x in rows], [float(x['py'])/.5 for x in rows],
                    style, color=color, linewidth=2, label=label)
        ax.add_patch(Rectangle((-1, -1), 2, 2, color='#666666', alpha=.35, label='Boîte statique'))
        ax.scatter([4], [0], marker='*', s=130, color='#228833', label='Destination')
        ax.set(title=title + ' : 11 → 12 allers-retours / 12', xlabel='x / échelle', xlim=(-4.5, 4.5), ylim=(-2.8, 2.8))
        ax.set_aspect('equal', adjustable='box')
        ax.grid(alpha=.2)
axes[0].set_ylabel('y / échelle')
handles, labels = axes[0].get_legend_handles_labels()
fig.legend(handles, labels, loc='lower center', ncol=4, frameon=False, fontsize=9)
fig.suptitle('Ancres Ground exactes — retour demi-échelle, observations Windows/Jolt')
fig.text(.5, .1, 'Même corps, limites et plafond 2048 ; poses échantillonnées, pas un certificat physique continu.', ha='center', fontsize=9)
fig.tight_layout(rect=(0, .24, 1, .92))
fig.savefig(p / 'journeys.png', dpi=150)
