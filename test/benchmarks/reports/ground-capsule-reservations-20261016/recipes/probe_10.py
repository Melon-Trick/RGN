from pathlib import Path
import copy
import hashlib
import json
import random
import shutil
import subprocess
import sys
import tempfile

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
sys.path.insert(0, str(ROOT / 'tools/editor/tests'))
from crowd_arrival_region import fixture
from crowd_audit import audit
from crowd_transform import quarter_turn
from arrival_subregions import fixture as reserved_fixture

identity = json.loads((ROOT / 'build/ground-departure-profile-20261015/candidate.json').read_text())
runner = Path(identity['path'])
assert hashlib.sha256(runner.read_bytes()).hexdigest() == identity['sha256']
historical = {row['case']: row for row in json.loads((ROOT / 'test/benchmarks/reports/ground-intent-continuation-20261015/capsule-results.json').read_text())}
LIVE = Path(tempfile.mkdtemp(prefix='rgn-capsule-reservations-'))
rows = []
try:
    for role in ('reserved',):
        for dynamics in ('original', 'slower', 'faster'):
            for transform in ('identity', 'quarter-turn'):
                for order in ('forward', 'reverse', 'shuffle-19'):
                    scene = fixture(False, 8)
                    for actor in scene['actors']:
                        actor['body'] = 0
                        actor['profile']['height'] = 1.2
                        if dynamics != 'original':
                            values = (2., 4., 6., 32.) if dynamics == 'slower' else (4.5, 12., 18., 96.)
                            actor['profile'].update(zip(('maximumSpeed', 'maximumAcceleration', 'maximumDeceleration', 'maximumJerk'), values))
                    if role == 'reserved':
                        scene['reservations'] = reserved_fixture('island64', 8)['reservations']
                        scene['editor_schema'] = 4
                        scene['reservations']['delay_step_seconds'] = .05
                        scene['reservations']['maximum_delay_steps'] = 200
                    if transform == 'quarter-turn':
                        scene = quarter_turn(scene)
                    if order == 'reverse':
                        scene['actors'].reverse()
                    elif order == 'shuffle-19':
                        random.Random(19).shuffle(scene['actors'])
                    key = f'{dynamics}-{transform}-{order}'
                    target = LIVE / role / key
                    target.mkdir(parents=True)
                    source = target / 'scene.json'
                    source.write_text(json.dumps(scene, separators=(',', ':')))
                    source_hash = hashlib.sha256(source.read_bytes()).hexdigest()
                    if role == 'local':
                        assert source_hash == historical[key]['input_sha256'], key
                    result = subprocess.run([str(runner), str(source), str(target / 'report.json'), '1800'], capture_output=True, timeout=120)
                    (target / 'run.log').write_bytes(result.stdout + result.stderr)
                    data = json.loads((target / 'report.json').read_text())
                    profile = scene['actors'][0]['profile']
                    assert all(a['body'] == 0 and a['profile']['height'] == profile['height']
                               and a['profile']['radius'] == profile['radius'] for a in scene['actors'])
                    heights = [point[2] for agent in data['agents'] for point in agent['trail']]
                    height_range = max(heights) - min(heights)
                    assert height_range <= profile['height'] - 2 * profile['radius']
                    projected = copy.deepcopy(scene)
                    for actor in projected['actors']:
                        actor['profile']['height'] = 2 * actor['profile']['radius']
                    projected_data = copy.deepcopy(data)
                    for agent in projected_data['agents']:
                        for point in agent['trail']:
                            point[2] = 0
                    checked = audit(projected_data, projected)
                    row = {'role': role, 'case': key, 'input_sha256': source_hash,
                           'runner_sha256': identity['sha256'], 'exit': result.returncode,
                           'axis_overlap_proven': True, 'foot_height_range_m': height_range,
                           'arrived': sum(a['arrival_s'] is not None for a in data['agents']),
                           'catalog': data['reservations']['catalog_result'],
                           'failures': [a['first_failure'] for a in data['agents'] if a['first_failure']], **checked}
                    row['passed'] = row['safety_passed'] and row['arrived'] == 8 and not row['failures']
                    assert row['safety_passed'], row
                    rows.append(row)
                    (LIVE / 'summary.json').write_text(json.dumps(rows, indent=2) + '\n')
                    print(role, key, row['arrived'], row['catalog']['status'], row['passed'], flush=True)
finally:
    shutil.copytree(LIVE, OUT / 'campaign-10', dirs_exist_ok=True)
