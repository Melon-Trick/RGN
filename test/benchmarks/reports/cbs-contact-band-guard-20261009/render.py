from pathlib import Path
import json
import sys

sys.path.insert(0, 'tools/visualization')
from render_cbs_policy_comparison import render

report=Path('test/benchmarks/reports/cbs-contact-band-guard-20261009')
render(json.loads((report/'large-plot.json').read_text()), '/tmp/rgn-cbs-contact-band-large.png',
       title='CBS · bandes de contact · grands retours', comparison_labels=('Avant', 'Après'),
       configuration_label='GCC 13 Windows Release · Volume 24 · facteur 1,25 · caps originaux')
