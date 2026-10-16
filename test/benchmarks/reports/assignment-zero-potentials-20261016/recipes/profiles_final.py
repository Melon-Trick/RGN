from pathlib import Path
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

identity = json.loads((OUT / 'candidate.json').read_text())
runner = Path(identity['path'])
assert hashlib.sha256(runner.read_bytes()).hexdigest() == identity['sha256']
LIVE = Path(tempfile.mkdtemp(prefix='rgn-departure-perf-'))
PERF = '/usr/lib/linux-tools/6.8.0-146-generic/perf'
FLAME = ROOT / 'tools/profiling/.cache/sources/FlameGraph'
rows = []
try:
    for case in ('8-island64-1s', '16-doorway64-1s', '16-island64-1s', '16-counterflow64-1s'):
        folder = LIVE / case
        folder.mkdir()
        source = OUT / 'reference-campaign' / case / 'scene.json'
        args = [PERF, 'record', '-e', 'cpu-clock:u', '-F', '499', '--call-graph', 'dwarf,65528', '-o', str(folder / 'perf.data'), '--', str(runner), str(source), str(folder / 'report.json'), '1800']
        result = subprocess.run(args, capture_output=True, timeout=120)
        (folder / 'run.log').write_bytes(result.stdout + result.stderr)
        data = json.loads((folder / 'report.json').read_text())
        original = json.loads((OUT / 'reference-campaign' / case / 'report.json').read_text())
        safety = audit(data, json.loads(source.read_text()))
        assert safety['safety_passed'], safety
        assert data['reservations']['catalog_result']['status'] == original['reservations']['catalog_result']['status']
        assert [a['arrival_s'] is not None for a in data['agents']] == [a['arrival_s'] is not None for a in original['agents']]
        commands = [([PERF, 'script', '--no-inline', '-i', str(folder / 'perf.data')], 'stacks.perf'),
                    (['perl', str(FLAME / 'stackcollapse-perf.pl'), '--all', str(folder / 'stacks.perf')], 'stacks.folded'),
                    (['perl', str(FLAME / 'flamegraph.pl'), '--hash', '--title', case + ' - configured departure window 5s', '--subtitle', 'Bounded CBS factor 1.25 / search 1s / 64MiB / 499Hz DWARF64K', '--factor', '.000001', '--countname', 'ms CPU', str(folder / 'stacks.folded')], 'flamegraph.svg'),
                    ([PERF, 'report', '--no-inline', '--stdio', '--no-children', '--percent-limit', '.8', '-i', str(folder / 'perf.data')], 'hotspots.txt')]
        for command, name in commands:
            with (folder / name).open('w') as stdout, (folder / (name + '.stderr')).open('w') as stderr:
                completed = subprocess.run(command, stdout=stdout, stderr=stderr, timeout=120)
            assert completed.returncode == 0
        total = unknown = cbs = queue = clocks = preparation = 0
        for line in (folder / 'stacks.folded').read_text().splitlines():
            stack, weight = line.rsplit(' ', 1)
            weight = int(weight)
            total += weight
            unknown += weight * ('[unknown]' in stack)
            cbs += weight * ('ReservationCbsScheduler::preview' in stack)
            queue += weight * ('CbsFocalOpen' in stack)
            clocks += weight * ('clock_gettime' in stack or 'steady_clock::now' in stack)
            preparation += weight * ('prepareReservationCatalog' in stack and 'ReservationCbsScheduler::preview' not in stack)
        row = {'case': case, 'command': args, 'runner_sha256': identity['sha256'], 'status': data['reservations']['catalog_result']['status'], 'safety_passed': True, 'same_arrival_and_status': True, 'work_counts_may_differ_under_profiled_deadline': True, 'cpu_period_ns': total, 'percent': {name: 100 * value / total for name, value in [('unknown', unknown), ('cbs', cbs), ('queue', queue), ('clocks', clocks), ('preparation', preparation)]}, 'catalog': data['reservations']['catalog_result']}
        rows.append(row)
        (LIVE / 'summary.json').write_text(json.dumps(rows, indent=2) + '\n')
        print(case, row['percent'], flush=True)
finally:
    shutil.copytree(LIVE, OUT / 'profiles-final', dirs_exist_ok=True)
