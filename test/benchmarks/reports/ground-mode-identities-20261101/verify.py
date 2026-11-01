from pathlib import Path
import hashlib, json, lzma, re, subprocess, tarfile

owner = Path(__file__).resolve().parent
root = owner.parents[3]
report = root / 'test/benchmarks/reports/ground-mode-identities-20261101'
report.mkdir(exist_ok=True)
name = 'modules/rgn-engine/include/rgn/motion/trajectory/smoothing_mode.h'
raw = (root / name).read_bytes().replace(b'\r\n', b'\n')
parent = subprocess.check_output(['git', 'show', '5743554fb:' + name], cwd=root).replace(b'\r\n', b'\n')
assert raw == parent
text = raw.decode()
for identifier, value in [('linear', 0), ('coordinateSearchPolyline', 7), ('gradientDescentPolyline', 8)]:
    assert re.search(r'\b' + identifier + r'\s*=\s*' + str(value) + r'\s*,', text)
curve = text[text.index('constexpr SmoothingCurve smoothingCurve'):text.index('constexpr SmoothingOptimizer smoothingOptimizer')]
assert re.search(r'case SmoothingMode::linear:\s*case SmoothingMode::coordinateSearchPolyline:\s*case SmoothingMode::gradientDescentPolyline:\s*return SmoothingCurve::polyline;', curve)
reference = root / 'test/benchmarks/reports/ground-terminal-profile-20261101'
index = json.loads((reference / 'archive.json').read_text())['files']
rows = []
with tarfile.open(reference / 'evidence.tar.xz', 'r:xz') as archive:
    for platform in ['windows', 'linux']:
        key = 'verified-journeys-' + platform + '/results.json'
        item = index[key]
        data = archive.extractfile(item['member']).read()
        assert len(data) == item['bytes'] and hashlib.sha256(data).hexdigest() == item['sha256']
        matrix = json.loads(data)
        counts = {}
        for row in matrix:
            mode = row['metrics']['smoothing']
            counts[mode] = counts.get(mode, 0) + 1
        assert counts == {'0': 24, '7': 12, '8': 12}
        rows.append({'platform': platform, 'counts_by_actual_mode_id': counts, 'result_sha256': item['sha256']})
result = {'source': name, 'source_lf_sha256': hashlib.sha256(raw).hexdigest(),
          'identical_to_parent_5743554fb': True,
          'identities': [{'id': 0, 'name': 'linear', 'curve': 'polyline'},
                         {'id': 7, 'name': 'coordinateSearchPolyline', 'curve': 'polyline'},
                         {'id': 8, 'name': 'gradientDescentPolyline', 'curve': 'polyline'}],
          'matrices': rows, 'scope': 'Read-only correction of legacy fixture labels; no navigation/test inputs changed or curve qualification inferred.'}
assert json.loads((report / 'audit.json').read_text()) == result
print('Verified two 48-case matrices: 24 linear, 12 coordinate-search polyline, 12 gradient-descent polyline each.')
