"""Verify isolated allocator contracts, injected failures and memory provenance."""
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
q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
assert len(q['categories'])==5 and digest((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
with ZipFile(folder/'evidence.zip') as archive:
    assert len(archive.namelist())==len(q['members']) and set(archive.namelist())==set(q['members'])
    raw={n:archive.read(n) for n in archive.namelist()}
for name,item in q['members'].items():
    assert len(raw[name])==item['bytes'] and digest(raw[name])==item['sha256']
before=json.loads(raw['before.json'])
changes=json.loads(raw['changes.json'])
assert len(changes)==2 and set(changes)==set(q['sources'])
for name,sha in q['sources'].items():
    old,new=(raw['sources/'+role+'/'+name] for role in ['before','after'])
    assert digest(old)==before['sources'][name] and digest(new)==sha
    text=old.replace(b'\r\n',b'\n').decode()
    for a,b in changes[name]:
        lines=text.splitlines(keepends=True)
        assert any(line.rstrip('\n')==a for line in lines)
        text=''.join(b+'\n' if line.rstrip('\n')==a else line for line in lines)
    assert text==new.replace(b'\r\n',b'\n').decode()
    if args.check_source:
        assert (root/name).read_bytes().replace(b'\r\n',b'\n')==new.replace(b'\r\n',b'\n')
annotation='NOLINTNEXTLINE(cppcoreguidelines-no-malloc)'
assert sum(raw['sources/after/'+n].decode().count(annotation) for n in q['sources'])==q['allocation_annotations']==8
pub=raw['sources/after/native/tests/ground_publication_failure_tests.cpp'].decode()
assert pub.count('if (!failed.load())\n                throw;')==q['guarded_catches']==2
findings=json.loads(raw['original-findings.json'])
assert len(findings)==q['baseline_fixtures']==2 and sum(len(r['diagnostics']) for r in findings)==q['baseline_diagnostics']==10
for row in findings:
    log=raw['original-logs/%04d.txt'%row['index']].decode()
    assert all(d['message'] in log for d in row['diagnostics'])
strict=json.loads(raw[q['strict_report']])
prefix=str(Path(q['strict_report']).parent).replace('\\','/')+'/'
assert strict['passed'] and len(strict['rows'])==2
for i,row in enumerate(strict['rows']):
    assert row['exit']==0 and row['sha256']==q['sources'][row['source']] and not raw[prefix+f'{i}.log']
assert len(q['feedback'])==4 and {(r['phase'],r['host']) for r in q['feedback']}=={(p,h) for p in ['before','after'] for h in ['windows','linux']}
expected={'rgn.ground-build-ownership','rgn.ground-publication-failure'}
for row in q['feedback']:
    run=json.loads(raw[row['report']])
    assert run['passed'] and not run['selection']['java'] and set(run['selected_tests'])==expected
    assert all(s['exit_code']==0 and s['passed'] for s in run['stages'])
    prefix=str(Path(row['report']).parent).replace('\\','/')+'/'
    xml=ET.fromstring(raw[prefix+'tests.xml'])
    assert len(xml.findall('.//testcase'))==2 and {r.attrib['name'] for r in xml.findall('.//testcase')}==expected
    assert not xml.findall('.//failure') and not xml.findall('.//error') and not xml.findall('.//skipped')
for host in ['windows','linux']:
    traces=[]
    for phase in ['before','after']:
        row=next(r for r in q['feedback'] if r['host']==host and r['phase']==phase)
        key=f'runs/{phase}/last-test.log' if host=='windows' else '/'.join(Path(row['report']).parts[:3])+'/last-test.log'
        lines=re.findall(r'^(?:graph auto|stream refinement)[^\n]*',raw[key].decode(),re.M)
        traces.append([line.rstrip('\r') for line in lines])
    assert len(traces[0])==5 and traces[0]==traces[1]
memory=json.loads(raw[q['memory_report']])
prefix=str(Path(q['memory_report']).parent).replace('\\','/')+'/'
assert memory['passed'] and len(memory['rows'])==2
for row in memory['rows']:
    assert row['compile_exit']==row['asan_exit']==row['memcheck_exit']==0
    assert '--soname-synonyms=somalloc=nouserintercepts' in row['valgrind_command']
    asan=raw[prefix+Path(row['source']).stem+'-asan.log']
    assert b'ERROR: AddressSanitizer' not in asan and b'runtime error:' not in asan
pinned=json.loads(raw[prefix+'pinned-memcheck.json'])
assert len(pinned)==2
counts={}
for row in pinned:
    assert row['exit']==0 and '--error-exitcode=99' in row['command']
    name=Path(row['binary']).name
    text=raw[prefix+name+'-pinned-memcheck.log'].decode()
    assert 'ERROR SUMMARY: 0 errors' in text and 'in use at exit: 0 bytes in 0 blocks' in text
    a,b=re.search(r'([\d,]+) allocs, ([\d,]+) frees',text).groups()
    assert a==b
    counts[name]=int(a.replace(',',''))
    if args.check_build:
        assert digest((root/row['binary']).read_bytes())==row['sha256']
assert counts=={'rgn.ground-build-ownership':695,'rgn.ground-publication-failure':285680}
assert sum(counts.values())==q['memcheck_allocations_and_frees']==286375
initial=raw[prefix+'ground_publication_failure_tests-memcheck-initial-interposition.log']
assert b'Mismatched free() / delete / delete []' in initial and b'graph sweep must reach publication' in initial
controls=json.loads(raw[q['controls_report']])
prefix=str(Path(q['controls_report']).parent).replace('\\','/')+'/'
assert controls['passed'] and sorted(r['diagnostics'] for r in controls['negative'])==[3,5]
for i,row in enumerate(controls['negative']):
    assert row['exit']!=0
    assert len(re.findall(rb'error:[^\n]+\[cppcoreguidelines-no-malloc,-warnings-as-errors\]',raw[prefix+f'no-annotation-{i}.log']))==row['diagnostics']
assert controls['interposition'][0]['exit']!=0 and controls['interposition'][1]['exit']==0
assert b'ERROR SUMMARY: 0 errors' in raw[prefix+'interposition-preserve-provider.log']
assert controls['memory_error_control']['exit']==99 and b'Invalid write' in raw[prefix+'invalid-write.log']
assert controls['unexpected']['compile_exit']==0 and controls['unexpected']['run_exit']==-6 and controls['unexpected']['core_dump_limit']==0
assert b'bad_alloc' in raw[prefix+'unexpected-run.log']
for row in before['libraries']:
    if args.check_build:
        assert digest((root/row['path']).read_bytes())==row['sha256']
assert len(before['libraries'])==4 and len(before['guards']['public_headers'])==193 and len(before['guards']['configuration'])==3
if args.check_source:
    for group in ['public_headers','configuration']:
        for name,sha in before['guards'][group].items():
            assert digest((root/name).read_bytes())==sha
assert q['remaining_baseline_fixtures']==10-2==8
assert q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
assert set(q['retirement'])=={'windows','linux'}
generated={Path(r['source']).stem:dict(sha256=r['binary_sha256'],bytes=r['binary_bytes']) for r in memory['rows']}
generated.update({r['path']:r for r in controls['generated']})
for host,item in q['retirement'].items():
    packed=(folder/item['file']).read_bytes()
    assert digest(packed)==item['sha256']
    receipt=json.loads(lzma.decompress(packed))
    assert receipt['removed'] and receipt['host']==host
    assert receipt['bytes']==item['bytes']==sum(r['bytes'] for r in receipt['files'])
    assert len(receipt['files'])==item['files']==len({r['path'] for r in receipt['files']})
    extra=0
    for row in receipt['files']:
        if 'archive_member' in row:
            data=raw[row['archive_member']]
            assert len(data)==row['bytes'] and digest(data)==row['sha256']
        else:
            assert host=='linux'
            binary=generated[Path(row['path']).name]
            assert row['sha256']==binary['sha256'] and row['bytes']==binary['bytes']
            extra+=1
        if host=='windows':
            relative=Path(row['path'].replace('\\','/'))
            assert not relative.is_absolute() and '..' not in relative.parts
            assert relative.parts[0] in {'receipt-input','source-before','before','after'} or relative.parts[0].startswith('rgn-allocation-')
            if args.check_source: assert not (root/'build/allocation-fixtures-20261025'/relative).exists()
        else:
            assert any(row['path'].startswith(p+'/') for p in receipt['roots'])
            assert all(p.startswith('/tmp/rgn-allocation-') and '..' not in Path(p).parts for p in receipt['roots'])
    assert extra==(5 if host=='linux' else 0)
print('Verified five categories:10baseline diagnostics/8allocator sites,2strict fixtures,8Native passes,partial ASan/UBSan,286375pinned Memcheck allocations/frees,active negative controls,4unchanged SDK libraries;8baseline fixtures remain.')
