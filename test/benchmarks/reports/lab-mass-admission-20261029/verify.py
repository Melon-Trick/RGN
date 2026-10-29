"""Replay retained numeric admission evidence; no build or physics execution."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
report = Path(__file__).resolve().parent
root = report.parents[3]
q = json.loads((report / 'qualification.json').read_text())
sha = lambda b: hashlib.sha256(b).hexdigest()
assert sha((report / 'evidence.tar.xz').read_bytes()) == q['archive_sha256']
assert sha((report / 'outcomes.png').read_bytes()) == q['visualization_sha256']


def verify_manifest(archive):
    for name, expected in json.load(archive.extractfile('MANIFEST.json')).items():
        data = archive.extractfile(name).read()
        assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name


def read_nested(archive, name):
    nested = tarfile.open(fileobj=io.BytesIO(archive.extractfile(name).read()))
    verify_manifest(nested)
    return nested


def one(archive, prefix, suffix):
    names = [n for n in archive.getnames() if n.startswith(prefix) and n.endswith(suffix)]
    assert len(names) == 1, names
    return archive.extractfile(names[0]).read()


def tests(archive, prefix):
    tree = ET.fromstring(one(archive, prefix, '/tests.xml'))
    return {t.attrib['name']: t.find('failure') is None and t.find('skipped') is None
            for t in tree.findall('.//testcase')}


def combined_tests(first, first_prefix, final, final_prefix):
    expected = {'rgn.lab-agent-body', 'rgn.lab-update-observation', 'rgn.lab-physics-admission',
                'rgn.lab-ground-physics', 'rgn.lab-procedural-hills', 'rgn.jolt-runtime'}
    before = tests(first, first_prefix)
    assert set(before) == expected and not before['rgn.lab-agent-body']
    assert all(passed for name, passed in before.items() if name != 'rgn.lab-agent-body')
    assert tests(final, final_prefix) == {'rgn.lab-agent-body': True}
    receipt = json.loads(one(final, final_prefix, '/regression.json'))
    assert receipt['passed'] and receipt['selection']['tests'] == ['lab-agent-body']
    output = one(final, final_prefix, '/tests.xml')
    for count in [b'physics_mass_initial_refusals=6',
                  b'physics_mass_replacement_refusals=18 preserved_steps=96',
                  b'physics_mass_admissions=36 driven_steps=24 force_refusals=6']:
        assert count in output, count


def compare(before, after, name):
    if name.endswith('/summary.json'):
        a, b = json.loads(before), json.loads(after)
        for field in ['initial_query_milliseconds', 'wall_clock_milliseconds']:
            del a['metrics'][field]
            del b['metrics'][field]
        assert a == b, name
    else:
        assert before == after, name


with tarfile.open(report / 'evidence.tar.xz') as current:
    verify_manifest(current)
    assert not json.loads(one(current, 'owner/red/', '/regression.json'))['passed']
    assert b'unrepresentable inverse mass refuses initial publication' in one(current, 'owner/red/', '/tests.log')
    for name, expected in q['sources_lf_sha256'].items():
        assert sha(current.extractfile('source/' + name).read()) == expected
        if args.check_source:
            assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == expected, name
    for name, expected in q['cache_files'].items():
        data = current.extractfile(expected['archive_name']).read()
        assert len(data) == expected['bytes'] and sha(data) == expected['sha256'], name
    after = json.load(current.extractfile('owner/probe-after.json'))
    for label, mass in [('denorm', '1.40129846e-45'), ('tiny', '1e-39')]:
        original = current.extractfile('owner/' + label + '.log').read()
        assert b'admitted=1' in original and b'step=0 finite=0 phase=1 failure=7' in original
        assert after[mass]['exit'] == 0 and 'admitted=0' in after[mass]['stdout']
        assert 'step=' not in after[mass]['stdout']
    rows = list(csv.reader(io.StringIO(current.extractfile('owner/outcomes.csv').read().decode())))
    assert rows[1:3] == [['1.40129846e-45', '1', '0', '0', 'no step'], ['1e-39', '1', '0', '0', 'no step']]
    assert all(row[1:] == ['1', '1', '1', '1'] for row in rows[3:])
    combined_tests(current, 'owner/windows/', current, 'owner/windows-final/')
    with read_nested(current, 'owner/linux-evidence.tar.xz') as linux:
        with read_nested(current, 'owner/linux-final-evidence.tar.xz') as final:
            combined_tests(linux, 'development/', final, 'development/')
            for archive in [linux, final]:
                result = json.load(archive.extractfile('results.json'))
                assert result['tools_before'] == result['tools_after'] and result['metadata_restored']
                assert result['raw_bytes'] < 67108864
            reviews = json.load(final.extractfile('results.json'))['stages']
            assert all(reviews[str(i) + '-' + mode]['exit'] == 0
                       for i in range(2) for mode in ['strict', 'cognitive'])
        parent = report.parent / 'terrain-derived-inputs-20261029'
        pq = json.loads((parent / 'qualification.json').read_text())
        assert sha((parent / 'evidence.tar.xz').read_bytes()) == pq['archive_sha256']
        with tarfile.open(parent / 'evidence.tar.xz') as old:
            with read_nested(old, 'owner/linux-evidence.tar.xz') as old_linux:
                windows_count = linux_count = 0
                for name, expected in q['cache_files'].items():
                    if '/physics-admission-contracts/' in name:
                        continue
                    prior = pq['cache_files'][name]
                    if 'archive_name' in prior:
                        before = old.extractfile(prior['archive_name']).read()
                    else:
                        alias = prior['alias']
                        before = old_linux.extractfile(alias['member']).read().replace(b'\r\n', b'\n')
                        if alias['newline'] == 'crlf':
                            before = before.replace(b'\n', b'\r\n')
                    assert len(before) == prior['bytes'] and sha(before) == prior['sha256']
                    compare(before, current.extractfile(expected['archive_name']).read(), name)
                    windows_count += 1
                for name in linux.getnames():
                    if name.startswith('outputs/flat/') or name.startswith('outputs/artifacts/procedural_hills/'):
                        compare(old_linux.extractfile(name).read(), linux.extractfile(name).read(), name)
                        linux_count += 1
                assert windows_count == linux_count == 17
print('Verified: reproduced nonfinite updates now refuse admission; 3 mass categories, 6 direct contracts/OS, 17 captures/OS and 4 focused reviews.')
