import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

root = Path.cwd()
parser = argparse.ArgumentParser()
parser.add_argument('binary', type=Path)
parser.add_argument('output', type=Path)
parser.add_argument('--returns', action='store_true')
parser.add_argument('--skip', nargs='*', default=[])
parser.add_argument('--mode', choices=('estimated_arrival', 'bounded_arrival', 'exact'),
                    default='estimated_arrival')
args = parser.parse_args()
sys.path.insert(0, str(root / 'tools/editor/tests'))
from formation_routing import replay

old = root / 'build/cbs-ees-20261009/history-inputs'
args.output.mkdir(parents=True, exist_ok=False)
digest = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
binary = args.binary.resolve()
frozen = digest(binary)
rows = []
for original in json.loads((old / 'summary.json').read_text()):
    name = original['name']
    if name in args.skip:
        continue
    if args.returns and not name.startswith('catalog-24-volume-True'):
        continue
    source = old / 'runs' / name / 'scene.json'
    scene = json.loads(source.read_text())
    scene['reservations']['cbs'].update(search_algorithm=args.mode,
                                       maximum_objective_factor=1. if args.mode == 'exact' else 1.25)
    folder = args.output / name
    row = {'name': name, 'source_sha256': digest(source), 'actors': len(scene['actors']),
           'caps': scene['reservations']['cbs'], 'passed': False}
    try:
        row.update(replay(binary, folder, name, scene))
        report = json.loads((folder / 'report.json').read_text())
        assert report['reservations']['cbs'] == row['caps']
        metrics = row['catalog']
        assert metrics['expansions'] <= row['caps']['maximum_expansions']
        assert metrics['admitted_nodes'] <= row['caps']['maximum_nodes']
        assert metrics['search_bytes'] <= row['caps']['maximum_bytes']
        row['passed'] = True
    except (AssertionError, subprocess.TimeoutExpired, OSError, ValueError, KeyError) as error:
        if (folder / 'summary.json').exists():
            row.update(json.loads((folder / 'summary.json').read_text()))
        row['error'] = str(error)
    rows.append(row)
    (args.output / 'summary.json').write_text(json.dumps(rows, indent=2) + '\n')
    print(name, 'passed', row['passed'], 'arrived', row.get('arrived'),
          'work', row.get('catalog', {}).get('expansions'), flush=True)
assert digest(binary) == frozen
(args.output / 'receipt.json').write_text(json.dumps({
    'binary_sha256': frozen, 'cases': len(rows), 'all_passed': all(r['passed'] for r in rows),
    'private_model_regularization': os.environ.get('RGN_CBS_PROBE_REGULARIZE'),
    'CPU_qualification': False,
}, indent=2) + '\n')
raise SystemExit(0 if rows and all(r['passed'] for r in rows) else 1)
