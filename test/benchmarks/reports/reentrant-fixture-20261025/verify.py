"""Verify reference-bound observer contracts without inventing move operations."""
from pathlib import Path
import argparse
import hashlib
import json
import lzma
import re
from zipfile import ZipFile
import xml.etree.ElementTree as ET

parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');parser.add_argument('--check-build',action='store_true')
args=parser.parse_args();folder=Path(__file__).resolve().parent;root=folder.parents[3]
digest=lambda data:hashlib.sha256(data).hexdigest()
q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
assert digest((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
with ZipFile(folder/'evidence.zip') as archive:
    assert len(archive.namelist())==len(q['members']) and set(archive.namelist())==set(q['members'])
    raw={n:archive.read(n) for n in archive.namelist()}
for name,row in q['members'].items():assert len(raw[name])==row['bytes'] and digest(raw[name])==row['sha256']
before=json.loads(raw['before.json']);changes=json.loads(raw['changes.json'])
assert len(changes)==len(q['sources'])==1 and set(changes)==set(q['sources'])
name,sha=next(iter(q['sources'].items()))
old,new=(raw['sources/'+role+'/'+name] for role in ['before','after'])
assert digest(old)==before['sources'][name] and digest(new)==sha
def body(data):return [s for s in data.decode().replace('\r\n','\n').splitlines() if s.strip() and not s.lstrip().startswith(('#include','//'))]
assert body(old)==body(new) and new.count(b'NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)')==3
lines=old.decode().replace('\r\n','\n').splitlines(keepends=True)
for edit in reversed(changes[name]):
    assert ''.join(lines[edit['start']:edit['end']])==edit['before']
    lines[edit['start']:edit['end']]=edit['after'].splitlines(keepends=True)
assert ''.join(lines)==new.decode().replace('\r\n','\n')
if args.check_source:assert (root/name).read_bytes().replace(b'\r\n',b'\n')==new.replace(b'\r\n',b'\n')
findings=json.loads(raw['original-findings.json'])
assert len(findings)==q['baseline_fixtures']==1 and len(findings[0]['diagnostics'])==q['baseline_diagnostics']==6
assert all(d['message'] in raw['original-logs/%04d.txt'%findings[0]['index']].decode() for d in findings[0]['diagnostics'])
strict=json.loads(raw[q['strict_report']]);prefix=str(Path(q['strict_report']).parent).replace('\\','/')+'/'
assert strict['passed'] and len(strict['rows'])==1 and strict['rows'][0]['exit']==0 and strict['rows'][0]['sha256']==sha and not raw[prefix+'0.log']
cases={'action_duplicate','transition_duplicate','provider_duplicate','action_remove','transition_remove','provider_remove','batch','copy','release'}
expected={'rgn.action-registry-reentrance'+('' if c=='action_duplicate' else '.'+c):c for c in cases}
assert len(q['feedback'])==4 and {(r['phase'],r['host']) for r in q['feedback']}=={(p,h) for p in ['before','after'] for h in ['windows','linux']}
for row in q['feedback']:
    run=json.loads(raw[row['report']]);prefix=str(Path(row['report']).parent).replace('\\','/')+'/'
    assert run['passed'] and not run['selection']['java'] and set(run['selected_tests'])==set(expected)
    assert all(s['passed'] and s['exit_code']==0 for s in run['stages'])
    xml=ET.fromstring(raw[prefix+'tests.xml']);tests=xml.findall('.//testcase')
    assert len(tests)==9 and {c.attrib['name'] for c in tests}==set(expected)
    assert not any(xml.findall('.//'+tag) for tag in ['error','failure','skipped'])
    log='runs/'+row['phase']+'/last-test.log' if row['host']=='windows' else '/'.join(Path(row['report']).parts[:3])+'/last-test.log'
    text=raw[log].decode().replace('\r\n','\n')
    values=dict(re.findall(r'\d+/\d+ Test: (\S+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',text,re.S))
    assert set(values)==set(expected) and all(values[n]==c+' reentrant action ownership passed\n' for n,c in expected.items())
controls=json.loads(raw[q['controls_report']]);prefix=str(Path(q['controls_report']).parent).replace('\\','/')+'/'
assert controls['passed'] and controls['negative_annotations']['exit']!=0
errors=re.findall(rb'error:[^\n]+\[([^\]]+)\]',raw[prefix+'no-annotations.stdout.log']+raw[prefix+'no-annotations.stderr.log'])
assert errors==[b'cppcoreguidelines-special-member-functions,-warnings-as-errors']*3
assert raw[prefix+'baseline.cpp']==old
assert len(controls['properties'])==4 and {(r['compiler'],r['phase']) for r in controls['properties']}=={(c,p) for c in ['g++','clang++-22'] for p in ['before','after']}
for row in controls['properties']:
    tag=row['compiler'].replace('+','p')+'-'+row['phase']
    assert row['exit']==0 and not raw[prefix+tag+'.stderr.log']
    assert not raw[prefix+tag+'-compile.stdout.log'] and not raw[prefix+tag+'-compile.stderr.log']
    assert raw[prefix+tag+'.stdout.log']==b'observer_types=3 reference_assignments_deleted=6 aggregate_capture=1\ncapture_releases=2 handler_releases=2 factory_copies=2\n'
    probe=raw[prefix+tag+'.cpp']
    assert b'static_assert(observerTraits<OwnedCapture> && observerTraits<Handler> && observerTraits<CopyingFactory>)' in probe
    assert b'CopyingFactory fromRvalue(std::move(original))' in probe
assert len(controls['asan'])==9 and {r['case'] for r in controls['asan']}==cases
assert not raw[prefix+'reentrant-asan-compile.stderr.log'] and not raw[prefix+'reentrant-asan-compile.stdout.log']
for row in controls['asan']:
    assert row['exit']==0 and not raw[prefix+'asan-'+row['case']+'.stderr.log']
    assert raw[prefix+'asan-'+row['case']+'.stdout.log']==(row['case']+' reentrant action ownership passed\n').encode()
assert len(controls['memory'])==2 and {r['case'] for r in controls['memory']}=={'copy','release'}
for row in controls['memory']:
    log=raw[prefix+'memcheck-'+row['case']+'.stderr.log']
    assert row['exit']==0 and b'ERROR SUMMARY: 0 errors' in log and b'All heap blocks were freed' in log
    match=re.search(rb'total heap usage: ([0-9,]+) allocs, ([0-9,]+) frees',log);assert match and match[1]==match[2]
    if args.check_build:assert digest((root/'build/Linux/editor-headless/native/tests/rgn.action-registry-reentrance').read_bytes())==row['binary_sha256']
assert json.loads(raw['objects-before.json'])==json.loads(raw['objects-after.json'])
assert len(before['libraries'])==4 and len(before['guards']['public_headers'])==193 and len(before['guards']['configuration'])==3
if args.check_build:
    for row in before['libraries']:assert digest((root/row['path']).read_bytes())==row['sha256']
if args.check_source:
    for group in ['public_headers','configuration']:
        for name,sha in before['guards'][group].items():assert digest((root/name).read_bytes())==sha
assert len(q['categories'])==5 and q['remaining_baseline_fixtures']==3 and q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
assert set(q['retirement'])=={'windows','linux'}
if 'retirement' in q:
    assert set(q['retirement'])=={'windows','linux'}
    generated={r['path']:r for r in controls['generated']}
    for host,item in q['retirement'].items():
        packed=(folder/item['file']).read_bytes();assert digest(packed)==item['sha256']
        receipt=json.loads(lzma.decompress(packed));assert receipt['removed']
        assert receipt['bytes']==item['bytes']==sum(r['bytes'] for r in receipt['files']) and len(receipt['files'])==item['files']
        for row in receipt['files']:
            if 'archive_member' in row:
                data=raw[row['archive_member']];assert len(data)==row['bytes'] and digest(data)==row['sha256']
            else:assert host=='linux' and row['sha256']==generated[row['path']]['sha256'] and row['bytes']==generated[row['path']]['bytes']
print('Verified:6baseline diagnostics,1strict fixture,36Native passes,3diagnostic controls,4GCC/Clang observer probes,9partial ASan/UBSan cases,2pinned Memcheck consumers,unchanged objects/SDK;3baseline fixtures remain.')
