from pathlib import Path
import hashlib
import json
import shutil
import sys
import tempfile

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
sys.path.insert(0, str(ROOT / 'tools/editor/tests'))
from arrival_subregions import fixture
from crowd_matrix import run

identity = json.loads((OUT / 'reference.json').read_text())
runner = Path(identity['path'])
assert hashlib.sha256(runner.read_bytes()).hexdigest() == identity['sha256']
LIVE = Path(tempfile.mkdtemp(prefix='rgn-departure-probe-'))
rows = []
try:
    for seconds in (1., 5.):
        for count in ((8, 16) if seconds == 1. else (16,)):
            for name in ('doorway64', 'island64', 'counterflow64'):
                scene = fixture(name, count)
                scene['editor_schema'] = 4
                scene['reservations']['delay_step_seconds'] = .05
                scene['reservations']['cbs']['maximum_seconds'] = seconds
                key = f'{count}-{name}-{int(seconds)}s'
                row = run(runner, LIVE, key, source_scene=scene, original_regions=scene)
                data = json.loads((LIVE / key / 'report.json').read_text())
                row.update(catalog=data['reservations']['catalog_result'], search_seconds=seconds,
                           window_seconds=data['reservations']['configured_maximum_delay_seconds'])
                assert row['safety_passed'] and row['window_seconds'] == 5., row
                rows.append(row)
                (LIVE / 'summary.json').write_text(json.dumps(rows, indent=2) + '\n')
                print(key, row['arrived'], row['catalog']['status'], row['catalog']['admitted_nodes'], row['catalog']['expansions'], flush=True)
finally:
    shutil.copytree(LIVE, OUT / 'reference-campaign', dirs_exist_ok=True)
