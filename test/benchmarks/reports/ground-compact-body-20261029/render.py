"""Plot actual logged rest heights; no predicted body path or continuous certificate."""
import importlib.util
import io
from pathlib import Path
import tarfile
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

p = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location('body_evidence', p/'verify.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
with tarfile.open(p/'evidence.tar.xz') as a:
    observations = {'Windows': module.body_log(a.extractfile('owner/windows-import-LastTest.log').read().decode())}
    with tarfile.open(fileobj=io.BytesIO(a.extractfile('owner/linux-final.tar.xz').read())) as linux:
        observations['Linux'] = module.body_log(linux.extractfile('LastTest.log').read().decode())
fig, axes = plt.subplots(1, 2, figsize=(10, 4.5), sharey=True)
colors = {.5: '#0072b2', 1: '#d55e00', 2: '#009e73'}
for ax, (platform, rows) in zip(axes, observations.items()):
    for scale in [.5, 1, 2]:
        selected = [x for x in rows if float(x['scale']) == scale]
        for phase, marker in [(0, 'o'), (1, 'x')]:
            values = selected[phase::2]
            xs, ys = [], []
            for row in values:
                half = float(row['half_height'])
                center = float(row['p'].split(',')[2])
                xs.append(half/scale + {.5: -.04, 1: 0, 2: .04}[scale])
                ys.append(abs(center - (.25*scale+half))/scale * 1000)
            ax.scatter(xs, ys, marker=marker, color=colors[scale], s=50,
                       label='Échelle ' + str(scale) if phase == 1 else None)
    ax.set(title=platform, xlabel='Demi-hauteur cylindrique / échelle', ylim=(-.06, 1.05),
           xticks=[0, .5, 1], xticklabels=['Sphère', 'Capsule 0,5', 'Capsule 1'])
    ax.grid(alpha=.2)
axes[0].set_ylabel('|Écart de hauteur du centre| × 1000 / échelle')
axes[1].legend(loc='upper left', frameon=False)
fig.suptitle('Support physique observé — 18 parcours par OS')
fig.text(.5, .08, 'Cercle : premier repos ; croix : repos après réveil et déplacement. Deux directions par forme.', ha='center', fontsize=9)
fig.text(.5, .025, 'Zoom sur les valeurs arrondies des logs ; borne de fixture : 50 dans ces unités. Pas de certificat continu.', ha='center', fontsize=9)
fig.tight_layout(rect=(0, .14, 1, .93))
fig.savefig(p/'body-support.png', dpi=150)
