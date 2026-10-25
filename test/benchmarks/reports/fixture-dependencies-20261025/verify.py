"""Independently check the include-only fixture qualification and retained logs."""
from pathlib import Path
import argparse
import hashlib
import json
import lzma
import re
import sys
import tarfile
from zipfile import ZipFile
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser()
parser.add_argument('--check-source',action='store_true')
parser.add_argument('--check-build',action='store_true')
args = parser.parse_args()
folder = Path(__file__).resolve().parent
root = folder.parents[3]
digest = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
assert len(q['categories']) == 4
assert digest((folder/'evidence.zip').read_bytes()) == q['evidence_sha256']
with ZipFile(folder/'evidence.zip') as archive:
    assert set(archive.namelist()) == set(q['members']) and len(archive.namelist()) == len(q['members'])
    raw = {name:archive.read(name) for name in archive.namelist()}
for name,item in q['members'].items():
    assert len(raw[name]) == item['bytes'] and digest(raw[name]) == item['sha256']
assert len(raw) == q['archive_receipt']['files']
assert sum(len(v) for v in raw.values()) == q['archive_receipt']['source_bytes']
before = json.loads(raw['before.json'])
findings = json.loads(raw['original-findings.json'])
assert len(q['sources']) == len(findings) == 23
assert sum(len(r['diagnostics']) for r in findings) == q['diagnostics'] == 47
strip = lambda text:'\n'.join(line for line in text.splitlines() if not re.match(r'^#include\s',line))
added = removed = 0
for row in q['sources']:
    name = row['source']
    old,new = (raw['sources/'+role+'/'+name] for role in ('before','after'))
    assert digest(old) == row['before_sha256'] == before['sources'][name]
    assert digest(old.replace(b'\r\n',b'\n')) == before['sources_lf'][name]
    assert digest(new) == row['after_sha256']
    a,b = (v.replace(b'\r\n',b'\n').decode() for v in (old,new))
    assert strip(a) == strip(b) and digest(strip(b).encode()) == row['non_include_lines_sha256']
    old_includes = [s for s in a.splitlines() if s.startswith('#include ')]
    new_includes = [s for s in b.splitlines() if s.startswith('#include ')]
    assert sorted(set(new_includes)-set(old_includes)) == sorted('#include '+s for s in row['added'])
    assert sorted(set(old_includes)-set(new_includes)) == sorted('#include '+s for s in row['removed'])
    added += len(row['added'])
    removed += len(row['removed'])
    if args.check_source:
        assert (root/name).read_bytes().replace(b'\r\n',b'\n') == new.replace(b'\r\n',b'\n')
for row in findings:
    assert all('misc-include-cleaner' in d['message'] for d in row['diagnostics'])
    log = raw['original-logs/%04d.txt'%row['index']].decode()
    assert all(d['message'] in log for d in row['diagnostics'])
review = json.loads(raw[q['strict_report']])
assert review['passed'] and len(review['rows']) == 23
strict_folder = str(Path(q['strict_report']).parent).replace('\\','/')
for index,row in enumerate(review['rows']):
    assert row['exit'] == 0 and not raw[strict_folder+f'/{index}.log']
    assert row['sha256'] == next(s['after_sha256'] for s in q['sources'] if s['source']==row['source'])

sys.path.insert(0,str(root/'tools/test'))
from development_scopes import compose_scopes
policy = json.loads(raw['policy-v2.json'])
_,selection = compose_scopes(policy,['fixture-dependencies','bindings'],[])
expected = {'rgn.'+name for name in selection['tests']}
assert len(expected) == 39
for host,entry in q['feedback'].items():
    run = json.loads(raw[entry['report']])
    prefix = str(Path(entry['report']).parent).replace('\\','/')+'/'
    assert run['passed'] and run['publication'] and run['selection'] == selection
    assert run['policy_sha256'] == digest(raw['policy-v2.json'])
    assert set(run['selected_tests']) == expected
    assert all(r['passed'] and r['exit_code'] == 0 for r in run['stages'])
    junit = ET.fromstring(raw[prefix+'tests.xml'])
    cases = junit.findall('.//testcase')
    assert len(cases)==39 and {t.attrib['name'] for t in cases} == expected
    assert not junit.findall('.//failure') and not junit.findall('.//error') and not junit.findall('.//skipped')
    java = raw[prefix+'java.log'].decode(errors='replace')
    assert 'BUILD SUCCESSFUL' in java and '> Task :nativeTest' in java and '> Task :verifyPublication' in java
    assert 'RGN Java binding test suite passed' in java
assert set(q['feedback']) == {'windows','linux'}
for entry in q['preparation_failures']:
    run = json.loads(raw[entry['report']])
    assert not run['passed'] and run['error']==entry['error']
assert q['remaining_baseline_fixtures'] == 39 - 23 == 16

parity = json.loads(raw['library-parity.json'])
expected_libraries = {p['path']:p for host in before['configured'].values() for p in host['libraries']}
prior_folder = folder.parent/'native-production-clarity-20261025'
prior_q = json.loads((prior_folder/'qualification.json').read_text(encoding='utf-8'))
assert digest((prior_folder/prior_q['evidence_file']).read_bytes()) == prior_q['evidence_sha256']
with tarfile.open(prior_folder/prior_q['evidence_file']) as archive:
    prior = json.load(archive.extractfile('after-native.json'))
expected_libraries.update({p['path']:p for p in next(r for r in prior if r['host']=='windows')['shared']})
assert {p['path'] for p in parity} == set(expected_libraries)
for item in parity:
    old = expected_libraries[item['path']]
    assert item['bytes'] == old['bytes'] and item['sha256'] == old['sha256']
    if args.check_build:
        assert digest((root/item['path']).read_bytes()) == item['sha256']
assert len(before['guards']['public_headers']) == q['public_headers'] == 193
assert len(before['guards']['configuration']) == q['configuration_files'] == 3
if args.check_source:
    for group in ('public_headers','configuration'):
        for name,sha in before['guards'][group].items():
            assert digest((root/name).read_bytes()) == sha
assert q['remaining'] == dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
assert set(q['retirement']) == {'windows','linux'}
for host,item in q['retirement'].items():
    packed = (folder/item['file']).read_bytes()
    assert digest(packed)==item['sha256']
    receipt = json.loads(lzma.decompress(packed))
    assert receipt['removed'] and receipt['host']==host
    assert receipt['bytes']==item['bytes']==sum(r['bytes'] for r in receipt['files'])
    assert len(receipt['files'])==item['files']==len({r['path'] for r in receipt['files']})
    for row in receipt['files']:
        archived = raw[row['archive_member']]
        assert len(archived)==row['bytes'] and digest(archived)==row['sha256']
        if host=='windows':
            relative = Path(row['path'].replace('\\','/'))
            assert not relative.is_absolute() and '..' not in relative.parts
            assert relative.parts[0]=='receipt-input' or relative.parts[0] in {'windows','source-before'} or relative.parts[0].startswith('rgn-fixture-imports-')
            if args.check_source:
                assert not (root/'build/fixture-dependencies-20261025'/relative).exists()
        else:
            assert any(row['path'].startswith(p+'/') for p in receipt['roots'])
            assert all(p.startswith('/tmp/rgn-fixture-imports-') and '..' not in Path(p).parts for p in receipt['roots'])
print(f'Verified four categories:23fixture bodies preserved,{added}added/{removed}removed imports,47diagnostics,23strict recipes,78contracts+FFM/publication,production library parity;16baseline fixtures remain.')
