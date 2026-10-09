"""Render retained native counters through the shared visualization tool."""
import json
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[4]
report = Path(__file__).resolve().parent
sys.path.insert(0, str(root / 'tools/visualization'))
from render_cbs_policy_comparison import render

before = json.loads((report.parent / 'cbs-ees-20261009/large-summary.json').read_text())
after = json.loads((report / 'ees-large/summary.json').read_text())
names = ('catalog-12-volume-True', 'catalog-24-volume-False', 'catalog-24-volume-True')
rows = []
for name in names:
    rows.append({'name': name,
                 'label': name.replace('catalog-', '').replace('-volume-', ' · ')
                              .replace('False', 'aller').replace('True', 'retour'),
                 'baseline': next(row for row in before if row['name'] == name),
                 'candidate': next(row for row in after if row['name'] == name)})
render([{'name': '', 'runs': rows}], sys.argv[1],
       title='CBS EES 1,25 · propagation fermée · trois replays',
       comparison_labels=('Avant', 'Après'),
       configuration_label='Windows x86_64 · GCC 13 Release · quota 1 000 000 · aucun verdict CPU')
