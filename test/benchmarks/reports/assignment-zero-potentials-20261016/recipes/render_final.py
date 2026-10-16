from pathlib import Path
import json
import sys

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
sys.path.insert(0, str(ROOT / 'tools/visualization'))
from render_crowd_arrival_region import render
import matplotlib.pyplot as plt
import numpy as np

DEST = ROOT / 'test/benchmarks/reports/assignment-zero-potentials-20261016/images'
DEST.mkdir(parents=True, exist_ok=True)
for key, label in [('8-island64-1s', '8 agents · îlot · recherche 1 s'),
                   ('16-doorway64-5s', '16 agents · porte · recherche 5 s'),
                   ('16-island64-1s', '16 agents · îlot · recherche 1 s'),
                   ('16-counterflow64-1s', '16 agents · croisement · recherche 1 s')]:
    render(OUT / 'reference-campaign' / key, OUT / 'final-campaign' / key, DEST / (key + '.png'),
           'Ground · ' + label + '\nFenêtre de départ 5 s · facteur 1,25 · 64 Mio',
           'Potentiels nuls omis')

ref = json.loads((OUT / 'reference-campaign/16-doorway64-5s/report.json').read_text())['reservations']['catalog_result']
after = json.loads((OUT / 'final-campaign/16-doorway64-5s/report.json').read_text())['reservations']['catalog_result']
fig, axes = plt.subplots(1, 3, figsize=(14, 5), facecolor='#f4f7fa')
for ax, field, scale, label in zip(axes, ('expansions', 'admitted_nodes', 'search_bytes'),
                                 (1e6, 1, 1048576), ('Travail (millions)', 'États admis', 'Recherche (Mio)')):
    values = [ref[field] / scale, after[field] / scale]
    ax.bar(['Référence', 'Optimisé'], values, color=['#718496', '#138b88'])
    ax.set(ylabel=label, ylim=(0, max(values) * 1.2))
    for i, value in enumerate(values):
        ax.text(i, value * 1.025, f'{value:.3f}' if scale > 1 else str(int(value)), ha='center')
    ax.spines[['top', 'right']].set_visible(False)
fig.suptitle('Même plan à 16 agents · porte\nFenêtre 5 s · recherche 5 s · facteur 1,25 · 64 Mio')
fig.tight_layout(rect=(0, 0, 1, .87))
fig.savefig(DEST / 'work-memory.png', dpi=140)
plt.close(fig)

rows = json.loads((OUT / 'profiles-final/summary.json').read_text())
x = np.arange(len(rows))
fig, ax = plt.subplots(figsize=(12, 6), facecolor='#f4f7fa')
base = np.zeros(len(rows))
for field, label, color in [('preparation', 'Préparation hors recherche', '#718496'),
                           ('cbs', 'Recherche CBS', '#138b88'), ('other', 'Autres', '#c88322')]:
    values = np.asarray([100 - row['percent']['preparation'] - row['percent']['cbs']
                         if field == 'other' else row['percent'][field] for row in rows])
    ax.bar(x, values, bottom=base, label=label, color=color)
    base += values
for i, row in enumerate(rows):
    ax.text(i, 103, f"Horloges : {row['percent']['clocks']:.1f}%", ha='center', fontsize=10)
ax.set(ylim=(0, 113), ylabel='Part des échantillons CPU (%)',
       xticks=x, xticklabels=['8 · îlot', '16 · porte', '16 · îlot', '16 · croisement'])
ax.spines[['top', 'right']].set_visible(False)
ax.legend(loc='upper center', bbox_to_anchor=(.5, -.09), ncol=3, frameon=False)
fig.suptitle('Profils finaux · 499 Hz, piles DWARF\nFenêtre 5 s · recherche 1 s · facteur 1,25 · 64 Mio')
fig.text(.5, .035, 'Les horloges sont incluses dans les phases ; profils distincts des comparatifs de temps.', ha='center')
fig.tight_layout(rect=(0, .09, 1, .9))
fig.savefig(DEST / 'profile-phases.png', dpi=140)
plt.close(fig)
print('six measured images rendered', flush=True)
