import json
from pathlib import Path

root = Path('build/rerun-removal/test/lab/artifacts')
results = []
for folder in sorted(root.iterdir()):
    if not folder.is_dir():
        continue
    summary = json.loads((folder / 'summary.json').read_text())
    events = [json.loads(line) for line in (folder / 'events.ndjson').read_text().splitlines()]
    frames = [json.loads(line) for line in (folder / 'frames.ndjson').read_text().splitlines()]
    geometry = [json.loads(line) for line in (folder / 'geometry.ndjson').read_text().splitlines()]
    assert events[0]['type'] == 'run_started', folder
    assert events[-1]['type'] == ('run_passed' if summary['passed'] else 'run_failed'), folder
    assert frames and frames[0]['step'] == 0, folder
    required = {'step', 'simulation_time', 'position', 'velocity', 'desired_velocity',
                'obstacle_position', 'goal_distance', 'clearance', 'obstacle_separation',
                'replans', 'obstacle_contacts', 'agent_half_extents', 'obstacle_half_extents'}
    assert all(required <= frame.keys() for frame in frames), folder
    assert all(a['simulation_time'] <= b['simulation_time'] for a, b in zip(frames, frames[1:])), folder
    types = {record['type'] for record in geometry}
    assert {'terrain', 'path'} <= types, folder
    assert not (folder / 'telemetry.rrd').exists(), folder
    assert not (folder / 'telemetry.mcap').exists(), folder
    results.append({'scenario': folder.name, 'navigation_passed': summary['passed'],
                    'frames': len(frames), 'geometry_records': len(geometry),
                    'types': sorted(types), 'telemetry_checked': True})
assert len(results) == 12, len(results)
print(json.dumps(results, indent=2))
