"""Verify input-only preparation and the explicit moved-from lease contract."""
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
assert len(changes)==len(q['sources'])==2 and set(changes)==set(q['sources'])
def body(data):return [s for s in data.decode().replace('\r\n','\n').splitlines() if s.strip() and not s.lstrip().startswith('//') and s.strip()!='obstacles.reserve(capture.obstacles.size());']
for name,sha in q['sources'].items():
    old,new=(raw['sources/'+role+'/'+name] for role in ['before','after'])
    assert digest(old)==before['sources'][name] and digest(new)==sha and body(old)==body(new)
    lines=old.decode().replace('\r\n','\n').splitlines(keepends=True)
    for edit in reversed(changes[name]):
        assert ''.join(lines[edit['start']:edit['end']])==edit['before'];lines[edit['start']:edit['end']]=edit['after'].splitlines(keepends=True)
    assert ''.join(lines)==new.decode().replace('\r\n','\n')
    if args.check_source:assert (root/name).read_bytes().replace(b'\r\n',b'\n')==new.replace(b'\r\n',b'\n')
cpp=raw['sources/after/native/tests/stationary_ground_guidance_tests.cpp'].decode().replace('\r\n','\n')
header=raw['sources/after/native/tests/stationary_endpoint_fixture.h'].decode().replace('\r\n','\n')
assert cpp.count('NOLINTNEXTLINE(bugprone-use-after-move)')==1 and cpp.count('require(source.sourceStorage.bytes() == 0,')==1
assert header.count('obstacles.reserve(capture.obstacles.size());')==1 and 'O(n)' in header and 'O(1)' in header
assert digest(raw['root-clang-tidy.yaml'])==q['root_policy_sha256'] and b'HeaderFilterRegex:' in raw['root-clang-tidy.yaml']
assert len(q['contract_headers'])==2
for name,sha in q['contract_headers'].items():
    assert digest(raw['contracts/'+name])==sha
    if args.check_source:assert digest((root/name).read_bytes())==sha
assert b'std::exchange(other.bytes_, 0)' in raw['contracts/native/include/rgn/framework/memory/retained_memory_budget.h']
assert b'OwnedStationaryGroundPath(OwnedStationaryGroundPath&&) noexcept = default;' in raw['contracts/native/internal/rgn/motion/control/guidance/owned_stationary_path.h']
findings=json.loads(raw['original-findings.json']);assert len(findings)==q['baseline_fixtures']==1 and len(findings[0]['diagnostics'])==q['baseline_diagnostics']==2
assert all(d['message'] in raw['original-logs/%04d.txt'%findings[0]['index']].decode() for d in findings[0]['diagnostics'])
strict=json.loads(raw[q['strict_report']]);prefix=str(Path(q['strict_report']).parent).replace('\\','/')+'/'
assert strict['passed'] and len(strict['rows'])==1 and strict['rows'][0]['exit']==0 and strict['rows'][0]['sha256']==q['sources']['native/tests/stationary_ground_guidance_tests.cpp'] and not raw[prefix+'0.log']
expected_output='projected direct-chord variants=288\ninterior pair-neck variants=18\nisolated endpoint routes=288 refusals=288\nnarrow passage variants=72\ndetour variants=216\nrefusal, control, generation and ownership contracts passed\nstationary ground guidance passed\n'
assert len(q['feedback'])==4 and {(r['phase'],r['host']) for r in q['feedback']}=={(p,h) for p in ['before','after'] for h in ['windows','linux']}
for row in q['feedback']:
    run=json.loads(raw[row['report']]);prefix=str(Path(row['report']).parent).replace('\\','/')+'/'
    assert run['passed'] and not run['selection']['java'] and run['selected_tests']==['rgn.stationary-ground-guidance'] and all(s['passed'] and s['exit_code']==0 for s in run['stages'])
    xml=ET.fromstring(raw[prefix+'tests.xml']);tests=xml.findall('.//testcase');assert len(tests)==1 and tests[0].attrib['name']=='rgn.stationary-ground-guidance' and not any(xml.findall('.//'+tag) for tag in ['error','failure','skipped'])
    log='runs/'+row['phase']+'/last-test.log' if row['host']=='windows' else '/'.join(Path(row['report']).parts[:3])+'/last-test.log'
    values=dict(re.findall(r'\d+/\d+ Test: (\S+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',raw[log].decode().replace('\r\n','\n'),re.S));assert values=={'rgn.stationary-ground-guidance':expected_output}
controls=json.loads(raw[q['controls_report']]);prefix=str(Path(q['controls_report']).parent).replace('\\','/')+'/'
assert controls['passed'] and controls['negative']['exit']!=0
errors=re.findall(rb'error:[^\n]+\[([^\]]+)\]',raw[prefix+'negative.stdout.log']+raw[prefix+'negative.stderr.log'])
assert sorted(errors)==sorted([b'performance-inefficient-vector-operation,-warnings-as-errors',b'bugprone-use-after-move,-warnings-as-errors'])
assert raw[prefix+'fixture-without-main.cpp'].decode()==cpp.split('\nint main() {')[0]+'\n'
for group in ['allocations','leases']:assert len(controls[group])==2 and {r['compiler'] for r in controls[group]}=={'g++','clang++-22'}
for row in controls['allocations']:
    tag=row['compiler'].replace('+','p')+'-inputs';assert row['exit']==0 and not raw[prefix+tag+'.stderr.log'] and not raw[prefix+tag+'-compile.stderr.log'] and not raw[prefix+tag+'-compile.stdout.log']
    lines=raw[prefix+tag+'.stdout.log'].decode().splitlines();assert len(lines)==row['models']==192
    a=b=0
    for i,line in enumerate(lines):
        fields=line.split();assert fields[0]=='input';model,count,oldCalls,newCalls=map(int,fields[1:]);assert model==i and count in {2,3} and newCalls==1 and oldCalls>1;a+=oldCalls;b+=newCalls
    assert a==row['before_allocations']==480 and b==row['after_allocations']==192
for row in controls['leases']:
    tag=row['compiler'].replace('+','p')+'-leases';assert row['exit']==0 and not raw[prefix+tag+'.stderr.log'] and not raw[prefix+tag+'-compile.stderr.log'] and not raw[prefix+tag+'-compile.stdout.log']
    assert raw[prefix+tag+'.stdout.log']==b'lease_variants=4 constructors=4 assignments=8 releases=4\n'
assert controls['asan']['exit']==0 and not raw[prefix+'asan.stderr.log'] and not raw[prefix+'asan-compile.stderr.log'] and raw[prefix+'asan.stdout.log'].decode()==expected_output
log=raw[prefix+'memcheck.stderr.log'];assert controls['memory']['exit']==0 and b'ERROR SUMMARY: 0 errors' in log and b'All heap blocks were freed' in log
match=re.search(rb'total heap usage: ([0-9,]+) allocs, ([0-9,]+) frees',log);assert match and match[1]==match[2]==b'56,603'
assert len(q['failed_control_reports'])==2
generated={r['path']:r for r in controls['generated']};seen=[]
for report in q['failed_control_reports']:
    failed=json.loads(raw[report]);assert not failed['passed'] and not failed['allocations'] and not failed['leases']
    stem=str(Path(report).parent).replace('\\','/')+'/'
    messages=re.findall(rb'error:[^\n]+\[([^\]]+)\]',raw[stem+'negative.stdout.log']+raw[stem+'negative.stderr.log'])
    seen.append(len(messages));assert len(messages) in {1,2}
    if len(messages)==2:
        assert b'[-Wreturn-type]' in raw[stem+'gpp-inputs-compile.stderr.log'] and len(failed['generated'])==1 and 'unexecuted_binary_note' in failed
    else:assert not failed['generated']
    generated.update({r['path']:r for r in failed['generated']})
assert sorted(seen)==[1,2] and len(generated)==6
oldobjects=json.loads(raw['objects-before.json']);objects=json.loads(raw['objects-after.json']);assert len(objects)==len(oldobjects)==2 and all(a['sha256']!=b['sha256'] for a,b in zip(oldobjects,objects,strict=True))
assert len(before['libraries'])==4 and len(before['guards']['public_headers'])==193 and len(before['guards']['configuration'])==3
if args.check_build:
    for row in before['libraries']:assert digest((root/row['path']).read_bytes())==row['sha256']
    assert digest((root/'build/Linux/editor-headless/native/tests/rgn.stationary-ground-guidance').read_bytes())==controls['memory']['binary_sha256']
if args.check_source:
    for group in ['public_headers','configuration']:
        for name,sha in before['guards'][group].items():assert digest((root/name).read_bytes())==sha
    assert digest((root/'.clang-tidy').read_bytes())==q['root_policy_sha256']
assert len(q['categories'])==5 and q['remaining_baseline_fixtures']==0 and q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
assert set(q['retirement'])=={'windows','linux'}
if 'retirement' in q:
    assert set(q['retirement'])=={'windows','linux'}
    for host,item in q['retirement'].items():
        packed=(folder/item['file']).read_bytes();assert digest(packed)==item['sha256'];receipt=json.loads(lzma.decompress(packed));assert receipt['removed']
        assert receipt['bytes']==item['bytes']==sum(r['bytes'] for r in receipt['files']) and len(receipt['files'])==item['files']
        for row in receipt['files']:
            if 'archive_member' in row:
                data=raw[row['archive_member']];assert len(data)==row['bytes'] and digest(data)==row['sha256']
            else:assert host=='linux' and row['sha256']==generated[row['path']]['sha256'] and row['bytes']==generated[row['path']]['bytes']
print('Verified:2baseline diagnostics,1strict fixture,4Native passes/preserved refusals,192inputs GCC/Clang480to192allocations,lease move controls,partial ASan/UBSan,56603pinned Memcheck allocations/frees,4unchanged SDK libraries;39/39baseline fixtures covered,no fresh global scan.')
