"""Verify retained source-observation evidence without extraction or test reruns."""
from pathlib import Path
import csv
import hashlib
import io
import json
import lzma
import re
import tarfile

report = Path(__file__).resolve().parent
index = json.loads((report/'archive.json').read_text())
sha = lambda raw: hashlib.sha256(raw).hexdigest()
archive = report/index['archive']
assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
members = {}
for name, item in index['files'].items():
    members.setdefault(item['member'], []).append((name, item))
saved = {}
seen = set()
with tarfile.open(archive, 'r:xz') as stream:
    for member in stream:
        assert member.isfile() and member.name in members
        raw = stream.extractfile(member).read()
        for name, item in members[member.name]:
            assert len(raw) == item['bytes'] and sha(raw) == item['sha256'], name
            seen.add(name)
            if (name in ['qualification.json', 'review-qualified.json', 'format.json', 'render.json', 'metrics.csv']
                    or name.startswith(('before-', 'candidate-', 'final-'))
                    and (name.endswith(('native.log.xz', 'command.json')) or '/source/' in name)):
                saved[name] = raw
assert seen == set(index['files'])
q = json.loads(saved['qualification.json'])
assert set(q) == {'windows', 'linux'}
for platform, result in q.items():
    assert (result['ctests'], result['categories'], result['observations'], result['refusals'], result['actual_steps']) == (1, 5, 18, 42, 60)
    cases = result['cases']
    assert len(cases) == 30 and len(set(tuple(c[:3]) for c in cases)) == 30
    assert [sum(int(c[i]) for c in cases) for i in [3, 4, 5]] == [18, 42, 60]
    for start in range(0, 30, 5):
        assert all(int(cases[i][6]) < int(cases[i+1][6]) for i in range(start, start+4))
    logs = {}
    for phase in ['before', 'candidate', 'final']:
        assert json.loads(saved[f'{phase}-{platform}/command.json'])['returncode'] == 0
        raw = lzma.decompress(saved[f'{phase}-{platform}/native.log.xz']).decode().replace('\r\n', '\n')
        logs[phase] = raw.split('Output:\n'+'-'*58+'\n', 1)[1].split('<end of output>', 1)[0]
    assert logs['candidate'] == logs['final']
    old = re.sub(r'applied_motion_contract_begin\n.*?applied_motion_contract cases=30 categories=5 observations=18 refusals=42 actual_steps=60\n', '', logs['final'], flags=re.S)
    assert old == logs['before'] and len(old.splitlines()) == result['old_lines']
    assert sha(old.encode()) == result['old_stdout_sha256']
    assert all(result[k] for k in ['historical_identical', 'candidate_final_identical', 'final_rebuild'])
    for name, digest in result['inputs'].items():
        assert sha(saved[f'final-{platform}/source/{name}'].replace(b'\r\n', b'\n')) == digest
reviews = json.loads(saved['review-qualified.json'])
formats = json.loads(saved['format.json'])
assert len(reviews) == 8 and len(formats) == 4
assert all(r['returncode'] == 0 for r in reviews) and all(r['passed'] for r in formats)
for row in reviews:
    assert row['lf_sha256'] == q['windows']['inputs'][row['source']] == q['linux']['inputs'][row['source']]
    assert any(f['source'] == row['source'] and f['lf_sha256'] == row['lf_sha256'] for f in formats)
rows = list(csv.reader(io.StringIO(saved['metrics.csv'].decode())))
assert len(rows) == 6 and len(rows[0]) == 5
for category, row in enumerate(rows[1:]):
    values = []
    for platform in ['windows', 'linux']:
        cases = [c for c in q[platform]['cases'] if int(c[2]) == category]
        values.extend([sum(int(c[3]) for c in cases), sum(int(c[4]) for c in cases)])
    assert list(map(int, row[1:])) == values
render = json.loads(saved['render.json'])
assert render['returncode'] == 0 and render['qualification_sha256'] == sha(saved['qualification.json'])
assert render['metrics_sha256'] == sha(saved['metrics.csv'])
assert render['png_sha256'] == sha((report/'observations.png').read_bytes())
storage = json.loads((report/'storage.json').read_text())
assert storage['logical_bytes'] <= 16*1024*1024 and not storage['linux']['present']
print('Verified one Lab CTest/OS;30 pairs/5 categories;60 actual steps;18 observations/42 refusals;old output exact;8 reviews;measured table.')
