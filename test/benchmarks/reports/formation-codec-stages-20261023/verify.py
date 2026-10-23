from pathlib import Path
import argparse
import hashlib
import io
import json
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
with zipfile.ZipFile(archive) as z:
    assert set(z.namelist()) == {r['path'] for r in proof['files']}
    for row in proof['files']:
        assert hashlib.sha256(z.read(row['path'])).hexdigest() == row['sha256'], row['path']
    journey_hashes = {}
    for host, size in [('windows', 819109), ('linux', 818060)]:
        for role in ['before', 'after']:
            label = role + '/' + host
            report = json.loads(z.read(label + '/regression.json'))
            assert report['passed'] and all(s['passed'] for s in report['stages'])
            tests = ET.fromstring(z.read(label + '/tests.xml')).findall('testcase')
            assert len(tests) == 9 and all(t.find('failure') is None for t in tests)
        a, b = [z.read('probe/' + host + '/' + role + '/probe.log') for role in ['before', 'after']]
        assert a == b and len(a) == size and a.splitlines()[-1] == b'summary,524,512,12'
        for role in ['before', 'after']:
            run = json.loads(z.read('probe/' + host + '/' + role + '/qualification.json'))
            assert run['passed'] and run['stdout_sha256'] == hashlib.sha256(a).hexdigest()
        journeys = json.loads(z.read('scripts/journeys-' + host + '.json'))
        assert journeys['passed'] and len(journeys['rows']) == 137
        assert sum(row['raw_equal'] for row in journeys['rows']) == 62
        for row in journeys['rows']:
            for role in ['before', 'after']:
                journey_hashes[host + '/' + role + '/' + row['path']] = row[role + '_sha256']
    seen = set()
    with tarfile.open(fileobj=io.BytesIO(z.read('journeys.tar.xz')), mode='r:xz') as t:
        for member in t:
            assert member.isfile() and member.name in journey_hashes
            assert hashlib.sha256(t.extractfile(member).read()).hexdigest() == journey_hashes[member.name]
            seen.add(member.name)
    assert seen == set(journey_hashes)
    equivalence = json.loads(z.read('scripts/source-equivalence.json'))
    assert equivalence['passed'] and sum(r['tokens'] for r in equivalence['rows']) == 808
    review = json.loads(z.read('review/qualification.json'))
    assert review['passed'] and review['baseline_cognitive_exit'] == 1
    assert len(review['stages']) == 6
    assert all(s['exit_code'] == 0 for s in review['stages'] if s['name'] != 'cognitive-0')
    assert 'complexity of 31' in z.read('review/cognitive-0.log').decode()
    assert all('--warnings-as-errors=readability-function-cognitive-complexity' in s['command']
               for s in review['stages'] if s['name'].startswith('cognitive-'))
    memory = z.read('memory/memory.log')
    assert b'243,602 allocs, 243,602 frees' in memory and b'All heap blocks were freed' in memory
    assert b'ERROR SUMMARY: 0 errors' in memory and b'suppressed: 0 from 0' in memory
    assert z.read('memory/stdout.log') == z.read('probe/linux/after/probe.log')
    assert not json.loads(z.read('scripts/initial-driver-rejection.json'))['accepted']
    for source in proof['sources']:
        archived = z.read('sources/' + source)
        assert archived == z.read('review-input/' + source)
        if args.current:
            assert (folder.parents[3] / source).read_bytes().replace(b'\r\n', b'\n') == archived.replace(b'\r\n', b'\n')
print('Verified formation codec: 524 exact cases/OS, nine contracts before and after per OS, '
      '137 journey artifacts/OS, 808 retained tokens, strict candidate gates, Memcheck243602 freed.')
