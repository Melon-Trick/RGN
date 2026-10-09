import hashlib
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/editor/tests'))
from coordination_maps import map_scenario
from coordination_variants import verify_consumers
from formation_routing import replay

output = Path(__file__).resolve().parent / 'maps'
output.mkdir(exist_ok=True)
rows = []
for name in ('city-blocks', 'serpentine-walls', 'slalom-gates', 'flight-asteroids'):
    source = ROOT / 'tools/editor/examples/campaign' / (name + '.json')
    authored = json.loads(source.read_text(encoding='utf-8'))
    for mode, factor in (('exact', 1.), ('bounded_arrival', 1.25)):
        for algorithm in ((0, 1) if authored['ground_mode'] else (0,)):
            for reverse in (False, True):
                key = f'{name}-{mode}-{algorithm}-{reverse}'
                scene = map_scenario(authored, algorithm, reverse, True)
                scene['reservations']['cbs'].update(search_algorithm=mode,
                                                  maximum_objective_factor=factor)
                row = {'name': key, 'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
                       'caps': scene['reservations']['cbs'], 'passed': False}
                try:
                    row.update(replay(ROOT / 'build/Windows/editor/tools/editor/rgn.editor-report.exe',
                                      output / key, key, scene))
                    verify_consumers(output / key / 'report.json', scene)
                    data = json.loads((output / key / 'report.json').read_text(encoding='utf-8'))
                    assert data['reservations']['cbs'] == scene['reservations']['cbs']
                    for metric, cap in (('expansions', 'maximum_expansions'),
                                        ('admitted_nodes', 'maximum_nodes'),
                                        ('search_bytes', 'maximum_bytes')):
                        assert row['catalog'][metric] <= row['caps'][cap]
                    row['passed'] = True
                except Exception as error:
                    row['error'] = repr(error)
                rows.append(row)
                (output / 'summary.json').write_text(json.dumps(rows, indent=2), encoding='utf-8')
                print(key, row['passed'], row.get('catalog', row.get('error')), flush=True)
assert len(rows) == 28
raise SystemExit(0 if all(row['passed'] for row in rows) else 1)
