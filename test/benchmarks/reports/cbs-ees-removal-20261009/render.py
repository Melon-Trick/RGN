from pathlib import Path
import json, sys
root=Path.cwd();report=root/'test/benchmarks/reports/cbs-ees-removal-20261009'
sys.path.insert(0,str(root/'tools/visualization'))
from render_cbs_policy_comparison import render
render(json.loads((report/'plot-input.json').read_text()),'/tmp/cbs-ees-removal-20261009.png',
       title='CBS · retrait EES, parcours borné conservé',comparison_labels=('Avant','Après'),
       configuration_label='Windows · GCC13 Release · borné 1,25 · 1 M contrôles / 4096 admissions / 64 Mio')
