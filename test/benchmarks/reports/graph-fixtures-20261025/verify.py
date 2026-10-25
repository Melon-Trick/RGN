"""Verify graph regression semantics, intentional diagnostics and scoped evidence."""
from pathlib import Path
import argparse
import hashlib
import json
import lzma
import re
from zipfile import ZipFile
import xml.etree.ElementTree as ET

parser=argparse.ArgumentParser()
parser.add_argument('--check-source',action='store_true')
parser.add_argument('--check-build',action='store_true')
args=parser.parse_args()
folder=Path(__file__).resolve().parent;root=folder.parents[3]
digest=lambda data:hashlib.sha256(data).hexdigest()
q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
assert digest((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
with ZipFile(folder/'evidence.zip') as archive:
    assert len(archive.namelist())==len(q['members']) and set(archive.namelist())==set(q['members'])
    raw={n:archive.read(n) for n in archive.namelist()}
for name,row in q['members'].items():assert len(raw[name])==row['bytes'] and digest(raw[name])==row['sha256']
before=json.loads(raw['before.json']);changes=json.loads(raw['changes.json'])
assert len(changes)==len(q['sources'])==2 and set(changes)==set(q['sources'])
annotations=0
def body(data):
    return [line for line in data.decode().replace('\r\n','\n').splitlines()
            if line.strip() and not line.lstrip().startswith(('#include','//'))]
for name,sha in q['sources'].items():
    old,new=(raw['sources/'+role+'/'+name] for role in ['before','after'])
    assert digest(old)==before['sources'][name] and digest(new)==sha and body(old)==body(new)
    annotations+=new.count(b'NOLINTNEXTLINE(')-old.count(b'NOLINTNEXTLINE(')
    lines=old.decode().replace('\r\n','\n').splitlines(keepends=True)
    for edit in reversed(changes[name]):
        assert ''.join(lines[edit['start']:edit['end']])==edit['before']
        lines[edit['start']:edit['end']]=edit['after'].splitlines(keepends=True)
    assert ''.join(lines)==new.decode().replace('\r\n','\n')
    if args.check_source:assert (root/name).read_bytes().replace(b'\r\n',b'\n')==new.replace(b'\r\n',b'\n')
assert annotations==3
assert b'std::mt19937 random(20102026);' in raw['sources/after/native/tests/deferred_visibility_tests.cpp']
kernel=raw['sources/after/native/tests/incremental_kernel_tests.cpp'].decode().replace('\r\n','\n')
assert 'std::mt19937 random(260620);' in kernel and 'static_assert(!RouteGraphView<ConversionOnlyEdge>);' in kernel
findings=json.loads(raw['original-findings.json'])
assert len(findings)==q['baseline_fixtures']==2 and sum(len(r['diagnostics']) for r in findings)==q['baseline_diagnostics']==34
for row in findings:assert all(d['message'] in raw['original-logs/%04d.txt'%row['index']].decode() for d in row['diagnostics'])
strict=json.loads(raw[q['strict_report']]);prefix=str(Path(q['strict_report']).parent).replace('\\','/')+'/'
assert strict['passed'] and len(strict['rows'])==2
for i,row in enumerate(strict['rows']):assert row['exit']==0 and row['sha256']==q['sources'][row['source']] and not raw[prefix+f'{i}.log']
expected={'rgn.deferred-visibility','rgn.incremental-kernel'}
assert len(q['feedback'])==4 and {(r['phase'],r['host']) for r in q['feedback']}=={(p,h) for p in ['before','after'] for h in ['windows','linux']}
outputs={}
for row in q['feedback']:
    run=json.loads(raw[row['report']]);prefix=str(Path(row['report']).parent).replace('\\','/')+'/'
    assert run['passed'] and not run['selection']['java'] and set(run['selected_tests'])==expected
    assert all(s['passed'] and s['exit_code']==0 for s in run['stages'])
    xml=ET.fromstring(raw[prefix+'tests.xml']);cases=xml.findall('.//testcase')
    assert len(cases)==2 and {c.attrib['name'] for c in cases}==expected
    assert not any(xml.findall('.//'+tag) for tag in ['error','failure','skipped'])
    log='runs/'+row['phase']+'/last-test.log' if row['host']=='windows' else '/'.join(Path(row['report']).parts[:3])+'/last-test.log'
    text=raw[log].decode().replace('\r\n','\n')
    values=dict(re.findall(r'\d+/\d+ Test: (\S+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',text,re.S))
    assert set(values)==expected
    assert values['rgn.deferred-visibility']=='deferred_graph_variants=512 evaluations=1772\npublic_deferred_pairs=10 expansions=14\ndeferred visibility contracts passed\n'
    assert values['rgn.incremental-kernel']=='incremental graph port: substitution, mutation/oracle, interruption, admission passed\n'
    outputs[row['phase'],row['host']]=values
for host in ['windows','linux']:assert outputs['before',host]==outputs['after',host]
controls=json.loads(raw[q['controls_report']]);prefix=str(Path(q['controls_report']).parent).replace('\\','/')+'/'
assert controls['passed'] and len(controls['negative_annotations'])==len(controls['negative_concepts'])==len(controls['memory'])==2
for i,row in enumerate(controls['negative_annotations']):
    log=raw[prefix+f'no-annotation-{i}.stdout.log']+raw[prefix+f'no-annotation-{i}.stderr.log']
    errors=re.findall(rb'error:[^\n]+\[([^\]]+)\]',log)
    expected=[b'bugprone-random-generator-seed,-warnings-as-errors']
    if row['source']=='incremental_kernel_tests.cpp':expected.append(b'bugprone-derived-method-shadowing-base-method,-warnings-as-errors')
    assert row['exit']!=0 and sorted(errors)==sorted(expected)
assert raw[prefix+'accepted-port.cpp'].decode().replace('\r\n','\n')==kernel.replace('Proxy edge(std::size_t)','Edge edge(std::size_t)')
assert {r['compiler'] for r in controls['negative_concepts']}=={'g++','clang++-22'}
for row in controls['negative_concepts']:
    tag=row['compiler'].replace('+','p')+'-accepted-port'
    log=raw[prefix+tag+'.stdout.log']+raw[prefix+tag+'.stderr.log']
    assert row['exit']!=0 and b'static assertion failed' in log and b'ConversionOnlyEdge' in log
    assert len(re.findall(rb'error:',log))==1
for row in controls['memory']:
    tag=Path(row['source']).stem+'-asan'
    assert row['compile_exit']==row['exit']==0 and not raw[prefix+tag+'.stderr.log']
    assert not raw[prefix+tag+'-compile.stderr.log'] and not raw[prefix+tag+'-compile.stdout.log']
    name='rgn.deferred-visibility' if 'deferred_visibility' in tag else 'rgn.incremental-kernel'
    assert raw[prefix+tag+'.stdout.log'].decode()==outputs['after','linux'][name]
assert json.loads(raw['objects-before.json'])==json.loads(raw['objects-after.json'])
assert len(before['libraries'])==4 and len(before['guards']['public_headers'])==193 and len(before['guards']['configuration'])==3
if args.check_build:
    for row in before['libraries']:assert digest((root/row['path']).read_bytes())==row['sha256']
if args.check_source:
    for group in ['public_headers','configuration']:
        for name,sha in before['guards'][group].items():assert digest((root/name).read_bytes())==sha
assert len(q['categories'])==5 and q['remaining_baseline_fixtures']==4
assert q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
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
            else:
                assert host=='linux' and row['sha256']==generated[row['path']]['sha256'] and row['bytes']==generated[row['path']]['bytes']
print('Verified:34baseline diagnostics,2strict graph fixtures,8Native passes,3intentional-diagnostic controls,2negative-port controls,2partial ASan/UBSan runs,4identical objects/SDK libraries;4baseline fixtures remain.')
