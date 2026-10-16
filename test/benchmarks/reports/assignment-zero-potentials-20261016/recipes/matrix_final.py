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

LIVE = Path(tempfile.mkdtemp(prefix='rgn-zero-delta-matrix-'))
rows = []
try:
    for role in ('reference', 'candidate'):
        identity = json.loads((OUT / (role + '.json')).read_text())
        runner = Path(identity['path'])
        assert hashlib.sha256(runner.read_bytes()).hexdigest() == identity['sha256']
        for mode in ('legacy', 'explicit'):
            for count in (4, 8, 16):
                for name in ('doorway64', 'island64', 'counterflow64'):
                    for transform in ('identity', 'quarter-turn'):
                        for order in ('forward', 'reverse', 'shuffle-19'):
                            scene = fixture(name, count)
                            if mode == 'explicit':
                                scene['editor_schema'] = 4
                                scene['reservations']['delay_step_seconds'] = .05
                            key = f'{role}-{mode}-{count}-{name}-{transform}-{order}'
                            row = run(runner, LIVE, key, order, transform,
                                      source_scene=scene, original_regions=scene)
                            data = json.loads((LIVE / key / 'report.json').read_text())
                            row.update(role=role, mode=mode, count=count, topology=name,
                                       runner_sha256=identity['sha256'],
                                       catalog=data['reservations']['catalog_result'],
                                       delay_step_seconds=data['reservations']['delay_step_seconds'],
                                       maximum_delay_seconds=data['reservations']['configured_maximum_delay_seconds'])
                            assert row['safety_passed'], row
                            rows.append(row)
                            (LIVE / 'summary.json').write_text(json.dumps(rows, indent=2) + '\n')
                            print(key, row['arrived'], row['catalog']['status'], flush=True)
finally:
    shutil.copytree(LIVE, OUT / 'matrix-final', dirs_exist_ok=True)
