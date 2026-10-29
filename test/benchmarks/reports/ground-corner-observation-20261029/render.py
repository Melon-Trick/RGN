"""Render the actual native/Jolt traces retained in this report, without rerunning them."""
import csv
import io
import os
from pathlib import Path
import tarfile
import tempfile

report = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix='rgn-corner-plot-') as scratch:
    os.environ['MPLCONFIGDIR'] = scratch
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from matplotlib.patches import Rectangle

    with tarfile.open(report / 'evidence.tar.xz') as archive:
        def rows(name):
            return list(csv.DictReader(io.StringIO(archive.extractfile(name).read().decode())))
        old = rows('reference/blocked.csv')
        new = rows('owner/windows-barrier-final/0.500000-0-0-1.csv')
    fig, axes = plt.subplots(1, 2, figsize=(10, 3.8), layout='constrained')
    for records, label, color in [(old, 'Avant : bloqué', '#c05834'),
                                   (new, 'Après : refus au pas 340', '#267a52')]:
        axes[0].plot([float(x['px'])/.5 for x in records],
                     [float(x['py'])/.5 for x in records], label=label, color=color)
        axes[1].plot([float(x['tick']) for x in records],
                     [float(x['px']) for x in records], label=label, color=color)
    axes[0].add_patch(Rectangle((-1, -1), 2, 2, color='#bec5ce', label='Boîte'))
    axes[0].scatter([-4, 4], [0, 0], marker='x', color='#20242a', label='Départ / but')
    axes[0].set(xlabel='X / échelle', ylabel='Y / échelle', xlim=(-4.5, 4.5), ylim=(-2, 2),
                title='Le premier coin est franchi, pas le parcours')
    axes[0].set_aspect('equal', adjustable='box')
    axes[1].set(xlabel='Pas physique (dt = 1/64 s)', ylabel='X observé (m)',
                title='Le plateau initial disparaît ; le refus reste visible', xlim=(200, 2050),
                ylim=(-.7, -.4))
    for ax in axes:
        ax.grid(alpha=.2)
        ax.legend(fontsize=8)
    fig.savefig(report / 'physical-corner.png', dpi=170)
