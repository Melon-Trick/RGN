from pathlib import Path
import argparse
import hashlib
import io
import json
import re
import tarfile
import xml.etree.ElementTree as ET
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument('--current', action='store_true')
args = parser.parse_args()
folder = Path(__file__).resolve().parent
proof = json.loads((folder / 'qualification.json').read_text())
archive = folder / 'evidence.zip'
assert proof['passed'] and hashlib.sha256(archive.read_bytes()).hexdigest() == proof['archive_sha256']
cpu = {'build_ms', 'build_phases_ms', 'calculation_ms', 'ground_stages_ns', 'last_audit_ms',
       'last_check_ms', 'last_step_ms', 'query_ms', 'recovery_ms'}
key = re.compile('"(?:' + '|'.join(sorted(cpu)) + r')"\s*:\s*')
decoder = json.JSONDecoder()

def masked(data):
    text = data.decode('utf-8')
    chunks, cursor = [], 0
    for match in key.finditer(text):
        if match.start() < cursor:
            continue
        _, end = decoder.raw_decode(text, match.end())
        chunks.extend([text[cursor:match.end()], 'null'])
        cursor = end
    chunks.append(text[cursor:])
    return hashlib.sha256(''.join(chunks).encode()).hexdigest()

with zipfile.ZipFile(archive) as z:
    assert set(z.namelist()) == {r['path'] for r in proof['files']}
    for row in proof['files']:
        assert hashlib.sha256(z.read(row['path'])).hexdigest() == row['sha256'], row['path']
    hashes, lexical = {}, {}
    for host, count in [('windows', 43), ('linux', 42)]:
        report = json.loads(z.read(host + '/regression.json'))
        assert report['passed'] and all(s['passed'] for s in report['stages'])
        tests = ET.fromstring(z.read(host + '/tests.xml')).findall('testcase')
        assert len(tests) == count and all(t.find('failure') is None for t in tests)
        if host == 'windows':
            assert 'rgn.editor' in report['selection']['targets']
            assert 'rgn.editor-cohort-controls' in report['selected_tests']
        journeys = json.loads(z.read('scripts/journeys-' + host + '.json'))
        strict = json.loads(z.read('scripts/lexical-' + host + '.json'))
        assert journeys['passed'] and strict['passed']
        assert len(journeys['rows']) == len(strict['rows']) == 41
        assert sum(r['raw_equal'] for r in journeys['rows']) == 2
        for row in journeys['rows']:
            for role in ['before', 'after']:
                hashes[host + '/' + role + '/' + row['path']] = row[role + '_sha256']
        for row in strict['rows']:
            assert row['before_masked_sha256'] == row['after_masked_sha256']
            for role in ['before', 'after']:
                lexical[host + '/' + role + '/' + row['path']] = row[role + '_masked_sha256']
    seen = set()
    with tarfile.open(fileobj=io.BytesIO(z.read('journeys.tar.xz')), mode='r|xz') as t:
        for member in t:
            assert member.isfile() and member.name in hashes
            data = t.extractfile(member).read()
            assert hashlib.sha256(data).hexdigest() == hashes[member.name]
            assert masked(data) == lexical[member.name]
            seen.add(member.name)
    assert seen == set(hashes) == set(lexical)
    equivalence = json.loads(z.read('scripts/source-equivalence.json'))
    assert equivalence['passed'] and len(equivalence['rows']) == 3
    assert sum(row['tokens'] for row in equivalence['rows']) == 2863
    review = json.loads(z.read('review/qualification.json'))
    assert review['passed'] and review['baseline_cognitive_exit'] == 1 and len(review['stages']) == 6
    assert all(s['exit_code'] == 0 for s in review['stages'] if s['name'] != 'cognitive-0')
    assert 'complexity of 29' in z.read('review/cognitive-0.log').decode()
    assert all('--warnings-as-errors=readability-function-cognitive-complexity' in s['command']
               for s in review['stages'] if s['name'].startswith('cognitive-'))
    assert (folder / 'runner.png').read_bytes() == z.read('figure/runner.png')
    for source in proof['sources']:
        archived = z.read('sources/' + source)
        assert archived == z.read('review-input/' + source)
        if args.current:
            assert (folder.parents[3] / source).read_bytes().replace(b'\r\n', b'\n') == archived.replace(b'\r\n', b'\n')
print('Verified Runner phases: Windows43/43 with GUI controls, Linux42/42; '
      '41 full reports per OS preserve every non-CPU byte; 2863 retained tokens and strict candidate gates.')
