"""Render four EES charge ledgers with the shared visualization tool."""
from pathlib import Path
import json
import sys

report = Path(__file__).resolve().parent
sys.path.insert(0, str(report.parents[3] / 'tools/visualization'))
from render_cbs_bound_queue import render

rows = json.loads((report / 'measurements.json').read_text())
labels = {'catalog-24-volume-True': 'standard', 'catalog-24-volume-True-mixed': 'mixte',
          'catalog-24-volume-True-order': 'ordre', 'catalog-24-volume-True-transform': 'repère'}
data = [dict(row, name=labels[row['name']]) for row in rows if row['mode'] == 'ees']
source = Path(sys.argv[2])
source.write_text(json.dumps(data), encoding='utf-8')
render(source, Path(sys.argv[1]), 'Windows x86_64 · GCC 13 Release · EES 1,25 · CPU')
