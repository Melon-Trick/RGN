import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/visualization'))
from render_cbs_policy_comparison import render

OUT = Path(__file__).resolve().parent
rows = json.loads((OUT / 'maps/summary.json').read_text(encoding='utf-8'))
runs = []
for case, label in (('serpentine-walls-exact-0-True', 'Serpentine · retour'),
                    ('slalom-gates-exact-0-True', 'Slalom · retour'),
                    ('flight-asteroids-exact-0-False', 'Astéroïdes · aller'),
                    ('flight-asteroids-exact-0-True', 'Astéroïdes · retour')):
    exact = next(x for x in rows if x['name'] == case)
    bounded = next(x for x in rows if x['name'] == case.replace('-exact-', '-bounded_arrival-'))
    assert exact['passed'] and bounded['passed']
    runs.append({'name': case, 'label': label, 'baseline': exact, 'candidate': bounded})
render([{'name': 'Modes publics', 'runs': runs}], OUT / 'mode-work.png',
       title='CBS · nouvelles cartes, budgets conservés',
       comparison_labels=('Exact', 'Borné 1,25'),
       configuration_label='Windows · GCC 13 Release · CPU · 1 M contrôles / 4 096 admissions / 64 MiB')
