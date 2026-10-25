"""Verify retained arithmetic controls, source changes and scoped native contracts."""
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
folder=Path(__file__).resolve().parent
root=folder.parents[3]
digest=lambda data:hashlib.sha256(data).hexdigest()
q=json.loads((folder/'qualification.json').read_text())
assert digest((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
with ZipFile(folder/'evidence.zip') as archive:
    assert len(archive.namelist())==len(q['members']) and set(archive.namelist())==set(q['members'])
    raw={n:archive.read(n) for n in archive.namelist()}
for name,row in q['members'].items():
    assert len(raw[name])==row['bytes'] and digest(raw[name])==row['sha256']
before=json.loads(raw['before.json'])
changes=json.loads(raw['changes.json'])
assert len(changes)==len(q['sources'])==2 and set(changes)==set(q['sources'])
for name,sha in q['sources'].items():
    old,new=(raw['sources/'+role+'/'+name] for role in ['before','after'])
    assert digest(old)==before['sources'][name] and digest(new)==sha
    lines=old.decode().replace('\r\n','\n').splitlines(keepends=True)
    for edit in reversed(changes[name]):
        assert ''.join(lines[edit['start']:edit['end']])==edit['before']
        lines[edit['start']:edit['end']]=edit['after'].splitlines(keepends=True)
    assert ''.join(lines)==new.decode().replace('\r\n','\n')
    assert old.count(b'NOLINT')==new.count(b'NOLINT')
    if args.check_source: assert (root/name).read_bytes().replace(b'\r\n',b'\n')==new.replace(b'\r\n',b'\n')
incremental=raw['sources/after/native/tests/incremental_tests.cpp'].decode()
assert 'const auto row = (id - 1) / side;' in incremental and 'static_cast<float>(row)' in incremental
voxel=raw['sources/after/native/tests/voxel_clearance_tests.cpp'].decode()
assert voxel.count('cellCount(size)')==1 and voxel.count('cellIndex(dimensions,')==3
assert 'static_cast<std::size_t>(size.x * size.y * size.z)' not in voxel
findings=json.loads(raw['original-findings.json'])
assert len(findings)==q['baseline_fixtures']==2 and sum(len(r['diagnostics']) for r in findings)==q['baseline_diagnostics']==12
for row in findings:
    assert all(d['message'] in raw['original-logs/%04d.txt'%row['index']].decode() for d in row['diagnostics'])
strict=json.loads(raw[q['strict_report']]); prefix=str(Path(q['strict_report']).parent).replace('\\','/')+'/'
assert strict['passed'] and len(strict['rows'])==2
for i,row in enumerate(strict['rows']):
    assert row['exit']==0 and row['sha256']==q['sources'][row['source']] and not raw[prefix+f'{i}.log']
expected={'rgn.voxel-clearance','rgn.incremental','rgn.incremental.dungeon','rgn.incremental.undulating'}
assert len(q['feedback'])==4 and {(r['phase'],r['host']) for r in q['feedback']}=={(p,h) for p in ['before','after'] for h in ['windows','linux']}
outputs={}
for row in q['feedback']:
    run=json.loads(raw[row['report']]);prefix=str(Path(row['report']).parent).replace('\\','/')+'/'
    assert run['passed'] and not run['selection']['java'] and set(run['selected_tests'])==expected
    assert all(s['passed'] and s['exit_code']==0 for s in run['stages'])
    xml=ET.fromstring(raw[prefix+'tests.xml']);cases=xml.findall('.//testcase')
    assert len(cases)==4 and {c.attrib['name'] for c in cases}==expected
    assert not any(xml.findall('.//'+tag) for tag in ['error','failure','skipped'])
    log='runs/'+row['phase']+'/last-test.log' if row['host']=='windows' else '/'.join(Path(row['report']).parts[:3])+'/last-test.log'
    text=raw[log].decode().replace('\r\n','\n')
    results=dict(re.findall(r'\d+/\d+ Test: (\S+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',text,re.S))
    assert set(results)==expected and 'removed since it exceeds' not in ''.join(results.values())
    outputs[row['phase'],row['host']]=results
for host in ['windows','linux']:
    assert outputs['before',host]==outputs['after',host]
    assert [len(outputs['after',host][n].splitlines()) for n in sorted(expected)]==[530,534,534,6]
controls=json.loads(raw[q['controls_report']]);prefix=str(Path(q['controls_report']).parent).replace('\\','/')+'/'
assert controls['passed'] and len(controls['rows'])==4
assert {(r['compiler'],r['role']) for r in controls['rows']}=={(c,r) for c in ['g++','clang++-22'] for r in ['candidate','old-count']}
wide='''static_cast<std::size_t>(size.x) * static_cast<std::size_t>(size.y)
               * static_cast<std::size_t>(size.z)'''
assert raw[prefix+'old-count.cpp'].decode().replace('\r\n','\n')==voxel.replace('\r\n','\n').replace(wide,'static_cast<std::size_t>(size.x * size.y * size.z)')
for row in controls['rows']:
    tag=row['compiler'].replace('+','p')+'-'+row['role']
    assert row['compile_exit']==0 and not raw[prefix+tag+'-compile.log']
    stderr=raw[prefix+tag+'-stderr.log']
    if row['role']=='old-count':
        assert row['exit']!=0 and b'signed integer overflow: 65536 * 65536' in stderr
    else:
        assert row['role']=='candidate' and row['exit']==0 and not stderr
        lines=raw[prefix+tag+'-stdout.log'].decode().splitlines()
        assert lines[0]=='small_cells=91125' and lines[-1]=='integer_rows=5625216'
        counts=indices=0
        for line in lines[1:-1]:
            kind,*values=line.split();values=list(map(int,values))
            if kind=='count':
                x,y,z,actual=values; assert actual==x*y*z;counts+=1
            else:
                assert kind=='index'
                sx,sy,sz,x,y,z,actual=values
                assert 0<=x<sx and 0<=y<sy and 0<=z<sz and actual==x+sx*y+sx*sy*z;indices+=1
        assert counts==5 and indices==135
assert controls['asan']['exit']==0 and not raw[prefix+'voxel-asan-stderr.log'] and not raw[prefix+'voxel-asan-compile.log']
asan=raw[prefix+'voxel-asan-stdout.log'].decode().splitlines()
assert asan==outputs['after','linux']['rgn.voxel-clearance'].splitlines()
old=json.loads(raw['objects-before.json']);new=json.loads(raw['objects-after.json'])
assert len(old)==len(new)==4 and sum(a==b for a,b in zip(old,new,strict=True))==2
assert all(a==b for a,b in zip(old,new,strict=True) if a['source'].endswith('incremental_tests.cpp'))
assert len(before['libraries'])==4 and len(before['guards']['public_headers'])==193 and len(before['guards']['configuration'])==3
if args.check_build:
    for row in before['libraries']:assert digest((root/row['path']).read_bytes())==row['sha256']
if args.check_source:
    for group in ['public_headers','configuration']:
        for name,sha in before['guards'][group].items():assert digest((root/name).read_bytes())==sha
assert len(q['categories'])==5 and q['remaining_baseline_fixtures']==6
assert q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
assert set(q['retirement'])=={'windows','linux'}
if 'retirement' in q:
    generated={r['path']:r for r in controls['generated']}
    for host,item in q['retirement'].items():
        packed=(folder/item['file']).read_bytes(); assert digest(packed)==item['sha256']
        receipt=json.loads(lzma.decompress(packed))
        assert receipt['removed'] and receipt['bytes']==item['bytes']==sum(r['bytes'] for r in receipt['files'])
        assert len(receipt['files'])==item['files']
        for row in receipt['files']:
            if 'archive_member' in row:
                data=raw[row['archive_member']]; assert len(data)==row['bytes'] and digest(data)==row['sha256']
            else:
                assert host=='linux' and row['sha256']==generated[row['path']]['sha256'] and row['bytes']==generated[row['path']]['bytes']
print('Verified:12baseline diagnostics,2strict fixtures,16Native passes/full outputs,2numeric positive/negative controls,partial ASan/UBSan,4SDK libraries;6baseline fixtures remain.')
