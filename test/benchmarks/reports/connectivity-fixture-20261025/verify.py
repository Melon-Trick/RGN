"""Verify unchanged graph contracts and measured fixture-input preparation."""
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
name,sha=next(iter(q['sources'].items()));old,new=(raw['sources/'+role+'/'+name] for role in ['before','after'])
assert digest(old)==before['sources'][name] and digest(new)==sha
oldtext=old.decode().replace('\r\n','\n');text=new.decode().replace('\r\n','\n')
lines=oldtext.splitlines(keepends=True)
for edit in reversed(changes[name]):
    assert ''.join(lines[edit['start']:edit['end']])==edit['before'];lines[edit['start']:edit['end']]=edit['after'].splitlines(keepends=True)
assert ''.join(lines)==text and old.count(b'NOLINT')==new.count(b'NOLINT')
def span(data,start,end):return data[data.index(start):data.index(end)]
for a,b in [('Snapshot capture(', 'void rows('),('void rows(', 'void variants('),('void publication()', 'void sparseAdmission()')]:assert span(oldtext,a,b)==span(text,a,b)
assert oldtext[oldtext.index('int main()'):]==text[text.index('int main()'):]
expected=span(oldtext,'void variants()','void publication()').replace('            std::vector<NavigationConnectivityNode> nodes;\n','').replace('            for (std::size_t node = 0; node < count; ++node)\n                nodes.push_back({node + 1, bounds});','            auto nodes = fixtureNodes(count, bounds);')
assert expected==span(text,'void variants()','void publication()')
expected=span(oldtext,'void sparseAdmission()','} // namespace').replace('    std::vector<NavigationConnectivityNode> nodes;\n    for (std::size_t node = 0; node < 128; ++node)\n        nodes.push_back({node + 1, {{0, 0, 0}, {1, 1, 1}}});','    const auto nodes = fixtureNodes(128, {{0, 0, 0}, {1, 1, 1}});')
assert expected==span(text,'void sparseAdmission()','} // namespace')
helper='''std::vector<NavigationConnectivityNode> fixtureNodes(std::size_t count, Aabb bounds) {
    std::vector<NavigationConnectivityNode> nodes;
    nodes.reserve(count);
    for (std::size_t node = 0; node < count; ++node)
        nodes.push_back({node + 1, bounds});
    return nodes;
}
'''
assert helper in text and 'O(n)' in text and 'O(1)' in text
if args.check_source:assert (root/name).read_bytes().replace(b'\r\n',b'\n')==new.replace(b'\r\n',b'\n')
findings=json.loads(raw['original-findings.json']);assert len(findings)==q['baseline_fixtures']==1 and len(findings[0]['diagnostics'])==q['baseline_diagnostics']==11
assert all(d['message'] in raw['original-logs/%04d.txt'%findings[0]['index']].decode() for d in findings[0]['diagnostics'])
strict=json.loads(raw[q['strict_report']]);prefix=str(Path(q['strict_report']).parent).replace('\\','/')+'/'
assert strict['passed'] and len(strict['rows'])==1 and strict['rows'][0]['exit']==0 and strict['rows'][0]['sha256']==sha and not raw[prefix+'0.log']
expected_output='connectivity storage: 45 variants, publication/ownership and sparse admission\n'
assert len(q['feedback'])==4 and {(r['phase'],r['host']) for r in q['feedback']}=={(p,h) for p in ['before','after'] for h in ['windows','linux']}
for row in q['feedback']:
    run=json.loads(raw[row['report']]);prefix=str(Path(row['report']).parent).replace('\\','/')+'/'
    assert run['passed'] and not run['selection']['java'] and run['selected_tests']==['rgn.connectivity-storage'] and all(s['passed'] and s['exit_code']==0 for s in run['stages'])
    xml=ET.fromstring(raw[prefix+'tests.xml']);tests=xml.findall('.//testcase');assert len(tests)==1 and tests[0].attrib['name']=='rgn.connectivity-storage'
    assert not any(xml.findall('.//'+tag) for tag in ['error','failure','skipped'])
    log='runs/'+row['phase']+'/last-test.log' if row['host']=='windows' else '/'.join(Path(row['report']).parts[:3])+'/last-test.log'
    values=dict(re.findall(r'\d+/\d+ Test: (\S+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',raw[log].decode().replace('\r\n','\n'),re.S))
    assert values=={'rgn.connectivity-storage':expected_output}
controls=json.loads(raw[q['controls_report']]);prefix=str(Path(q['controls_report']).parent).replace('\\','/')+'/'
assert controls['passed'] and controls['unreserved']['exit']!=0
errors=re.findall(rb'error:[^\n]+\[([^\]]+)\]',raw[prefix+'unreserved.stdout.log']+raw[prefix+'unreserved.stderr.log'])
assert errors==[b'performance-inefficient-vector-operation,-warnings-as-errors']
assert raw[prefix+'unreserved.cpp'].decode().replace('\r\n','\n')==text.replace('    nodes.reserve(count);\n','')
assert raw[prefix+'fixture-without-main.cpp'].decode()==text.split('\nint main() {')[0]+'\n'
assert len(controls['allocations'])==2 and {r['compiler'] for r in controls['allocations']}=={'g++','clang++-22'}
for row in controls['allocations']:
    tag=row['log_prefix'];assert row['exit']==0 and not raw[prefix+tag+'.stderr.log'] and not raw[prefix+tag+'-compile.stderr.log'] and not raw[prefix+tag+'-compile.stdout.log']
    output=raw[prefix+tag+'.stdout.log'];assert output==raw[prefix+row['compiler'].replace('+','p')+'.stdout.log']
    original=raw[prefix+row['compiler'].replace('+','p')+'-compile.stderr.log'];assert b'[-Wreturn-type]' in original and b'error:' not in original
    lines=output.decode().splitlines();assert len(lines)==row['models']==16
    a=b=0
    for i,line in enumerate(lines):
        fields=line.split();assert fields[0]=='input';shape,count,oldCalls,newCalls,oldCap,newCap=map(int,fields[1:])
        assert shape==i and newCalls==(1 if count else 0) and newCalls<=oldCalls and count<=newCap<=oldCap
        a+=oldCalls;b+=newCalls
    assert a==row['before_allocations']==59 and b==row['after_allocations']==13
assert controls['asan']['exit']==0 and not raw[prefix+'asan.stderr.log'] and not raw[prefix+'asan-compile.stderr.log'] and raw[prefix+'asan.stdout.log'].decode()==expected_output
log=raw[prefix+'memcheck.stderr.log'];assert controls['memory']['exit']==0 and b'ERROR SUMMARY: 0 errors' in log and b'All heap blocks were freed' in log
match=re.search(rb'total heap usage: ([0-9,]+) allocs, ([0-9,]+) frees',log);assert match and match[1]==match[2]
oldobjects=json.loads(raw['objects-before.json']);objects=json.loads(raw['objects-after.json']);assert len(objects)==len(oldobjects)==2 and all(a['sha256']!=b['sha256'] for a,b in zip(oldobjects,objects,strict=True))
assert len(before['libraries'])==4 and len(before['guards']['public_headers'])==193 and len(before['guards']['configuration'])==3
if args.check_build:
    for row in before['libraries']:assert digest((root/row['path']).read_bytes())==row['sha256']
    assert digest((root/'build/Linux/editor-headless/native/tests/rgn.connectivity-storage').read_bytes())==controls['memory']['binary_sha256']
if args.check_source:
    for group in ['public_headers','configuration']:
        for name,sha in before['guards'][group].items():assert digest((root/name).read_bytes())==sha
assert len(q['categories'])==5 and q['remaining_baseline_fixtures']==1 and q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
assert set(q['retirement'])=={'windows','linux'}
if 'retirement' in q:
    assert set(q['retirement'])=={'windows','linux'};generated={r['path']:r for r in controls['generated']}
    for host,item in q['retirement'].items():
        packed=(folder/item['file']).read_bytes();assert digest(packed)==item['sha256'];receipt=json.loads(lzma.decompress(packed));assert receipt['removed']
        assert receipt['bytes']==item['bytes']==sum(r['bytes'] for r in receipt['files']) and len(receipt['files'])==item['files']
        for row in receipt['files']:
            if 'archive_member' in row:
                data=raw[row['archive_member']];assert len(data)==row['bytes'] and digest(data)==row['sha256']
            else:assert host=='linux' and row['sha256']==generated[row['path']]['sha256'] and row['bytes']==generated[row['path']]['bytes']
print('Verified:11baseline diagnostics,1strict fixture,4Native passes/45graph variants,16input models GCC/Clang59to13allocations,partial ASan/UBSan,pinned Memcheck,4unchanged SDK libraries;1baseline fixture remains.')
