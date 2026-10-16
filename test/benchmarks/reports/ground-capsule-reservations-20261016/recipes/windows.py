from pathlib import Path
import copy
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
sys.path.insert(0, str(ROOT / 'tools/editor/tests'))
from crowd_audit import audit
identity = json.loads((ROOT / 'build/ground-departure-profile-20261015/candidate.json').read_text())
runner = Path(identity['path'])
assert hashlib.sha256(runner.read_bytes()).hexdigest() == identity['sha256']
LIVE = Path(tempfile.mkdtemp(prefix='rgn-capsule-window-'))
rows = []
try:
    for steps in (200, 400):
        source = json.loads((OUT / 'campaign/reserved/slower-identity-forward/scene.json').read_text())
        source['reservations']['maximum_delay_steps'] = steps
        target = LIVE / str(steps)
        target.mkdir()
        (target / 'scene.json').write_text(json.dumps(source, separators=(',', ':')))
        result = subprocess.run([str(runner), str(target / 'scene.json'), str(target / 'report.json'), '1800'], capture_output=True, timeout=120)
        (target / 'run.log').write_bytes(result.stdout + result.stderr)
        data = json.loads((target / 'report.json').read_text())
        heights = [p[2] for a in data['agents'] for p in a['trail']]
        assert max(heights) - min(heights) <= .6
        projected = copy.deepcopy(source)
        for a in projected['actors']:
            a['profile']['height'] = 2 * a['profile']['radius']
        projected_data = copy.deepcopy(data)
        for a in projected_data['agents']:
            for p in a['trail']:
                p[2] = 0
        checked = audit(projected_data, projected)
        assert checked['safety_passed'], checked
        row = {'delay_steps': steps, 'window_seconds': data['reservations']['configured_maximum_delay_seconds'],
               'arrived': sum(a['arrival_s'] is not None for a in data['agents']),
               'catalog': data['reservations']['catalog_result'], **checked}
        rows.append(row)
        (LIVE / 'summary.json').write_text(json.dumps(rows, indent=2) + '\n')
        print(steps, row['arrived'], row['catalog'], flush=True)
finally:
    shutil.copytree(LIVE, OUT / 'windows', dirs_exist_ok=True)
