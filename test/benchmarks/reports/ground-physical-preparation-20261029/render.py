"""Render native/Jolt captures; no navigation or persistent plotting cache."""
import csv
import io
import os
from pathlib import Path
import tarfile
import tempfile

p = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix='rgn-physical-preparation-plot-') as temp:
    os.environ['MPLCONFIGDIR'] = temp
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from matplotlib.patches import Rectangle
    with tarfile.open(p / 'evidence.tar.xz') as a:
        def rows(mode):
            return [x for x in csv.DictReader(io.StringIO(a.extractfile(
                'owner/windows-mode-' + str(mode) + '/0.500000-0-0-1.csv').read().decode())) if x['leg'] == '0']
        linear, prepared = rows(0), rows(7)
    fig, axes = plt.subplots(1, 2, figsize=(10, 3.8), layout='constrained')
    for data, label, color in [(linear, 'Linéaire : refus', '#bd5934'),
                                (prepared, 'Préparée : aller complet', '#267a52')]:
        axes[0].plot([float(x['px'])/.5 for x in data], [float(x['py'])/.5 for x in data],
                     color=color, label=label)
    axes[0].add_patch(Rectangle((-1, -1), 2, 2, color='#bec5ce', label='Boîte'))
    axes[0].scatter([-4, 4], [0, 0], marker='x', color='#20242a', label='Départ / but')
    axes[0].set(xlabel='X / échelle', ylabel='Y / échelle', xlim=(-4.5, 4.5), ylim=(-2, 2),
                title='Même physique, préparation existante différente')
    axes[0].set_aspect('equal', adjustable='box')
    axes[0].legend(fontsize=8)
    axes[1].bar(['Linéaire\n0', 'Coordonnées\n7', 'Gradient\n8'], [0, 11, 11],
                color=['#bd5934', '#267a52', '#3889a5'])
    axes[1].axhline(12, color='#69717b', linestyle='--', linewidth=1)
    for i, count in enumerate([0, 11, 11]):
        axes[1].text(i, count + .2, str(count) + '/12', ha='center')
    axes[1].set(ylabel='Allers-retours physiques complets', ylim=(0, 13.5),
                title='Un retour reste refusé sous les deux préparateurs')
    for ax in axes:
        ax.grid(axis='y', alpha=.2)
    fig.savefig(p / 'physical-preparation.png', dpi=170)
