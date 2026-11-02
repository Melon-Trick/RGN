"""Verify retained targeted evidence without extraction or build/test execution."""
from pathlib import Path
import csv
import hashlib
import io
import json
import lzma
import math
import re
import tarfile

report = Path(__file__).resolve().parent
index = json.loads((report / 'archive.json').read_text())
archive = report / index['archive']
sha = lambda raw: hashlib.sha256(raw).hexdigest()
assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
by_member = {}
for name, entry in index['files'].items():
    by_member.setdefault(entry['member'], []).append((name, entry))
saved = {}
seen = set()
with tarfile.open(archive, 'r:xz') as stream:
    for member in stream:
        assert member.isfile() and member.name in by_member
        raw = stream.extractfile(member).read()
        for name, entry in by_member[member.name]:
            assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256'], name
            seen.add(name)
            if (name in ['qualification.json', 'review-qualified.json', 'format.json',
                         'figure-metrics.json', 'render.json']
                    or name.startswith(('before-', 'red-', 'candidate-', 'final-'))
                    and (name.endswith(('native.log', 'inputs.json', 'command.json', 'dense-gate.csv.xz'))
                         or '/source/' in name)):
                saved[name] = raw
assert seen == set(index['files'])
q = json.loads(saved['qualification.json'])
assert set(q) == {'windows', 'linux'}
metrics = json.loads(saved['figure-metrics.json'])
for platform, result in q.items():
    assert (result['ctests'], result['categories'], result['arrivals'], result['refusals']) == (5, 5, 36, 24)
    assert result['frames'] == (10531 if platform == 'windows' else 10532)
    assert len(result['cases']) == 30 and len(set(tuple(c[:3]) for c in result['cases'])) == 30
    assert sum(int(c[4]) for c in result['cases']) == result['frames']
    assert sum(int(c[5]) for c in result['cases']) == 36
    assert all(result[k] for k in ['red_witness', 'candidate_final_csv_identical', 'final_rebuild'])
    for phase, code in [('before', 0), ('red', 1), ('candidate', 0), ('final', 0)]:
        assert json.loads(saved[f'{phase}-{platform}/command.json'])['returncode'] == code
    red = saved[f'red-{platform}/native.log'].decode()
    assert 'late parent cancellation and crossed observations refuse before cohort publication' in red
    def outputs(raw):
        return dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', raw.decode().replace('\r\n', '\n'), re.S))
    before = outputs(saved[f'before-{platform}/native.log'])
    final = outputs(saved[f'final-{platform}/native.log'])
    assert len(before) == len(final) == 5 and before.keys() == final.keys()
    final['rgn.editor-cohort-publication'] = re.sub(
        r'cohort_gate_contract_begin\n.*?cohort_gate_contract cases=30 categories=5 arrivals=36 refusals=24\n',
        '', final['rgn.editor-cohort-publication'], flags=re.S)
    for name in before:
        normalize = lambda text: re.sub(r'Ran (\d+) tests in [\d.]+s', r'Ran \1 tests in <elapsed>s', text)
        assert normalize(before[name]) == normalize(final[name]), name
    native = ['rgn.editor-actor-continuation', 'rgn.editor-cohort-publication', 'rgn.editor-initial-braking']
    assert sum(result['historical'][name]['lines'] for name in native) == 58
    assert all(before[name] == final[name] for name in native)
    for name, digest in result['inputs'].items():
        raw = saved[f'final-{platform}/source/{name}'].replace(b'\r\n', b'\n')
        assert sha(raw) == digest
    trace = lzma.decompress(saved[f'final-{platform}/artifacts/dense-gate.csv.xz'])
    assert len(trace) == result['csv_bytes'] and sha(trace) == result['csv_sha256']
    assert trace == lzma.decompress(saved[f'candidate-{platform}/artifacts/dense-gate.csv.xz'])
    groups = {}
    for row in csv.DictReader(io.StringIO(trace.decode())):
        key = int(row['case'])
        groups.setdefault(key, {}).setdefault(int(row['frame']), []).append(row)
    assert sorted(groups) == [1, 6, 11, 16, 21, 26]
    for measurement in metrics[platform]:
        frames = groups[measurement['case']]
        assert sorted(frames) == list(range(1, measurement['frames'] + 1))
        before = None
        minimum = math.inf
        radius = None
        for frame, rows in sorted(frames.items()):
            assert [int(r['actor']) for r in rows] == list(range(6))
            points = [[float(r[a]) for a in ('x', 'y', 'z')] for r in rows]
            assert all(math.isfinite(x) for p in points for x in p)
            current = [float(r['radius']) for r in rows]
            assert radius is None or radius == current
            radius = current
            if before is not None:
                for i in range(6):
                    for j in range(i + 1, 6):
                        origin = [before[i][a] - before[j][a] for a in range(3)]
                        direction = [points[i][a] - points[j][a] - origin[a] for a in range(3)]
                        length = sum(x*x for x in direction)
                        t = min(1., max(0., -sum(x*y for x, y in zip(origin, direction))/length)) if length else 0.
                        gap = math.sqrt(sum((x+t*y)**2 for x, y in zip(origin, direction))) - radius[i] - radius[j]
                        minimum = min(minimum, gap)
            before = points
        assert minimum >= 0 and abs(minimum - measurement['minimum_swept_gap']) < 1e-10
        assert measurement['offline_intervals'] == measurement['frames'] - 1
reviews = json.loads(saved['review-qualified.json'])
formats = json.loads(saved['format.json'])
assert len(reviews) == 10 and all(r['returncode'] == 0 for r in reviews)
assert len(formats) == 5 and all(r['passed'] for r in formats)
for row in reviews:
    assert row['lf_sha256'] == q['windows']['inputs'][row['source']] == q['linux']['inputs'][row['source']]
    assert any(f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] for f in formats)
render = json.loads(saved['render.json'])
assert render['qualification_sha256'] == sha(saved['qualification.json'])
assert render['png_sha256'] == sha((report/'dense.png').read_bytes())
storage = json.loads((report/'storage.json').read_text())
assert storage['logical_bytes'] <= 16*1024*1024 and not storage['linux']['present']
print('Verified 5 targeted CTests/OS;30 cases/5 categories;36 arrivals/24 non-publications;58 old native lines exact;10 reviews;native swept-gap figure.')
