"""Plot actual native/Jolt observations from the retained before/after reports."""
import csv
import io
import os
from pathlib import Path
import tarfile
import tempfile

p = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix='rgn-rounded-plot-') as temp:
    os.environ['MPLCONFIGDIR'] = temp
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from matplotlib.patches import Rectangle

    def rows(archive, name):
        return list(csv.DictReader(io.StringIO(archive.extractfile(name).read().decode())))
    with tarfile.open(p.parent / 'ground-corner-observation-20261029/evidence.tar.xz') as a:
        old = rows(a, 'owner/windows-barrier-final/1.000000-0-1-1.csv')
    with tarfile.open(p / 'evidence.tar.xz') as a:
        new = rows(a, 'owner/barrier-final/1.000000-0-1-1.csv')
    fig, axes = plt.subplots(1, 2, figsize=(10, 3.8), layout='constrained')
    for data, label, color in [(old, 'Avant : premier coin', '#bf5a32'),
                                (new, 'Après : coin suivant', '#267a52')]:
        axes[0].plot([float(x['px']) for x in data], [float(x['py']) for x in data],
                     color=color, label=label)
        axes[1].plot([float(x['tick'])/64 for x in data], [abs(float(x['px'])) for x in data],
                     color=color, label=label)
    axes[0].add_patch(Rectangle((-1, -1), 2, 2, color='#bec5ce', label='Boîte'))
    axes[0].scatter([4, -4], [0, 0], color='#20242a', marker='x', label='Départ / but')
    axes[0].set(xlabel='X (m)', ylabel='Y (m)', title='Un coin franchi, parcours encore incomplet',
                xlim=(-4.5, 4.5), ylim=(-2, 2))
    axes[0].set_aspect('equal', adjustable='box')
    axes[1].set(xlabel='Temps physique (s)', ylabel='Distance à la couture X = 0 (m)',
                title='Approche asymptotique encore ouverte', xlim=(0, 32))
    axes[1].set_yscale('log')
    for ax in axes:
        ax.grid(alpha=.2)
        ax.legend(fontsize=8)
    fig.savefig(p / 'rounded-step.png', dpi=170)
