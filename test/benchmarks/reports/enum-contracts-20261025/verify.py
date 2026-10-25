"""Check narrow enum warning qualification and original unknown-input regressions."""
from pathlib import Path
import argparse
import hashlib
import json
import lzma
import re
import sys
from zipfile import ZipFile
import xml.etree.ElementTree as ET
from coff_contract import normalized

parser=argparse.ArgumentParser()
parser.add_argument('--check-source',action='store_true')
parser.add_argument('--check-build',action='store_true')
args=parser.parse_args()
folder=Path(__file__).resolve().parent
root=folder.parents[3]
digest=lambda data:hashlib.sha256(data).hexdigest()
q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
assert len(q['categories'])==5
assert digest((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
with ZipFile(folder/'evidence.zip') as archive:
    assert len(archive.namelist())==len(q['members']) and set(archive.namelist())==set(q['members'])
    # O(T) temporary report bytes for T decoded bytes, no SDK extraction/cache.
    raw={n:archive.read(n) for n in archive.namelist()}
for name,item in q['members'].items():
    assert len(raw[name])==item['bytes'] and digest(raw[name])==item['sha256']
assert sum(map(len,raw.values()))==q['archive_receipt']['source_bytes']
before=json.loads(raw['before.json'])
changes=json.loads(raw['changes.json'])
assert set(changes)=={'native/tests/controller_prediction_tests.cpp','native/tests/movement_preparation_tests.cpp',
                      'native/internal/rgn/engine/plugins/plugin_query_configuration.h'}
for name,sha in q['sources'].items():
    old,new=raw['sources/before/'+name],raw['sources/after/'+name]
    assert digest(old)==before['sources'][name] and digest(new)==sha
    text=old.replace(b'\r\n',b'\n').decode()
    for a,b in changes.get(name,[]):
        assert text.count(a)==1
        text=text.replace(a,b)
    assert text==new.replace(b'\r\n',b'\n').decode()
    if args.check_source:
        assert (root/name).read_bytes().replace(b'\r\n',b'\n')==new.replace(b'\r\n',b'\n')
def skeleton(data):
    text='\n'.join(s for s in data.replace(b'\r\n',b'\n').decode().splitlines()
                   if not s.startswith('#include ') and not s.lstrip().startswith('//'))
    text=''.join(text.split())
    return text.replace('else{output=static_cast<Output>(input-1);}','elseoutput=static_cast<Output>(input-1);')
for name in changes:
    assert skeleton(raw['sources/before/'+name])==skeleton(raw['sources/after/'+name])
findings=json.loads(raw['original-findings.json'])
assert len(findings)==q['baseline_fixtures']==3 and sum(len(r['diagnostics']) for r in findings)==q['baseline_diagnostics']==25
for row in findings:
    log=raw['original-logs/%04d.txt'%row['index']].decode()
    assert all(d['message'] in log for d in row['diagnostics'])
annotation='NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)'
assert sum(raw['sources/after/'+name].decode().count(annotation) for name in changes)==q['qualified_cast_sites']==4
mode=raw['contracts/native/include/rgn/motion/control/movement_prediction_mode.h'].decode()
options=raw['contracts/native/include/rgn/planning/core/query_options.h'].decode()
assert 'enum class MovementPredictionMode : std::int32_t' in mode
assert 'enum class SearchAlgorithm {' in options and 'enum class Heuristic {' in options
header=raw['sources/after/native/internal/rgn/engine/plugins/plugin_query_configuration.h'].decode()
assert 'return valid && policy.valid();' in header and 'if (input == 0)' in header
assert 'output = static_cast<Output>(input - 1);' in header
review=json.loads(raw[q['strict_report']])
assert review['passed'] and len(review['rows'])==5
prefix=str(Path(q['strict_report']).parent).replace('\\','/')+'/'
for index,row in enumerate(review['rows']):
    assert row['exit']==0 and row['sha256']==q['sources'][row['source']]
    assert not raw[prefix+f'{index}.log']
probe=json.loads(raw[q['probe_report']])
assert probe['passed'] and [len(r['diagnostics']) for r in probe['negative_rows']]==[1,2,1]
prefix=str(Path(q['probe_report']).parent).replace('\\','/')+'/'
pattern=rb'error: The value[^\n]+\[clang-analyzer-optin.core.EnumCastOutOfRange,-warnings-as-errors\]'
for index,row in enumerate(probe['negative_rows']):
    assert row['exit']!=0 and len(re.findall(pattern,raw[prefix+f'without-annotation-{index}.log']))==[1,2,1][index]
assert [r['diagnostics'] for r in probe['classifier']]==[3,0]
assert len(re.findall(pattern,raw[prefix+'checker-cases.log']))==3
assert not re.findall(pattern,raw[prefix+'checker-known.log'])
assert 'Unfixed undefinedUnfixed()' in raw[prefix+'checker-cases.cpp'].decode()
assert b'Unfixed' not in raw[prefix+'fixed-runtime.cpp']
assert [r['compiler'] for r in probe['runtime']]==['g++','clang++-22']
for row in probe['runtime']:
    assert row['compile_exit']==row['run_exit']==0 and row['cases']==18
    assert not raw[prefix+row['compiler']+'-run.log']

sys.path.insert(0,str(root/'tools/test'))
from development_scopes import compose_scopes
policy=json.loads(raw['policy-v2.json'])
assert len(q['feedback'])==5 and sum(r['tests'] for r in q['feedback'])==43
assert {(r['phase'],r['host']) for r in q['feedback']}=={('before','windows'),('before','linux'),('after','windows'),('after','linux'),('restored','windows')}
for entry in q['feedback']:
    run=json.loads(raw[entry['report']])
    names=['enum-contracts','bindings'] if entry['phase']=='after' else ['enum-contracts']
    _,selection=compose_scopes(policy,names,[])
    expected={'rgn.'+s for s in selection['tests']}
    assert run['passed'] and run['selection']==selection and set(run['selected_tests'])==expected
    assert run['policy_sha256']==digest(raw['policy-v2.json'])
    assert all(s['passed'] and s['exit_code']==0 for s in run['stages'])
    prefix=str(Path(entry['report']).parent).replace('\\','/')+'/'
    xml=ET.fromstring(raw[prefix+'tests.xml'])
    tests=xml.findall('.//testcase')
    assert len(tests)==entry['tests']==len(expected) and {t.attrib['name'] for t in tests}==expected
    assert not xml.findall('.//failure') and not xml.findall('.//error') and not xml.findall('.//skipped')
    if entry['phase']=='after':
        java=raw[prefix+'java.log'].decode(errors='replace')
        assert run['publication'] and 'BUILD SUCCESSFUL' in java and '> Task :nativeTest' in java and '> Task :verifyPublication' in java
        assert 'RGN Java binding test suite passed' in java
old,new=(json.loads(raw['objects-'+side+'.json']) for side in ['before','after'])
assert len(old)==len(new)==q['total_objects']==10
assert sum(a==b for a,b in zip(old,new,strict=True))==q['identical_objects']==9
changed=[(a,b) for a,b in zip(old,new,strict=True) if a!=b]
assert len(changed)==1 and changed[0][0]['host']=='windows' and changed[0][0]['source']=='native/tests/controller_prediction_tests.cpp'
assert digest(raw['object-proof/reference.obj'])==changed[0][0]['sha256']
assert digest(raw['object-proof/candidate.obj'])==changed[0][1]['sha256']
assert normalized(raw['object-proof/reference.obj'])==normalized(raw['object-proof/candidate.obj'])
exact=json.loads(raw['object-review-exact.json'])
assert exact['current_source_restored'] and exact['compile_exit']==0
assert exact['before_object_sha256']==changed[0][0]['sha256'] and exact['after_object_sha256']==changed[0][1]['sha256']
failed=json.loads(raw['reconstruction-attempt/result.json'])
assert not failed['old_identity_reproduced'] and failed['actual_sha256']!=failed['expected_initial_sha256']
libraries=json.loads(raw['libraries-after.json'])
assert sum(r['sha256']==r['after_sha256'] for r in libraries)==3
assert [r['path'] for r in libraries if r['sha256']!=r['after_sha256']]==['build/Windows/editor/native/librgn_c.dll']
assert len(before['guards']['public_headers'])==193 and len(before['guards']['configuration'])==3
if args.check_build:
    for row in new:
        assert digest((root/row['path']).read_bytes())==row['sha256']
    for row in libraries:
        assert digest((root/row['path']).read_bytes())==row['after_sha256']
if args.check_source:
    for group in ['public_headers','configuration']:
        for name,sha in before['guards'][group].items():
            assert digest((root/name).read_bytes())==sha
assert q['remaining_baseline_fixtures']==13-3==10
assert q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
assert set(q['retirement'])=={'windows','linux'}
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
        elif host=='windows':
            assert row['path'].replace('\\','/')=='object-review/reference.obj'
            failed=json.loads(raw['reconstruction-attempt/result.json'])
            assert row['sha256']==failed['actual_sha256'] and row['bytes']==failed['bytes']
            extra+=1
        else:
            last=probe['runtime'][-1]
            assert row['path'].endswith('/fixed-runtime') and row['sha256']==last['binary_sha256'] and row['bytes']==last['binary_bytes']
            extra+=1
        if host=='windows':
            relative=Path(row['path'].replace('\\','/'))
            assert not relative.is_absolute() and '..' not in relative.parts
            assert relative.parts[0] in {'receipt-input','source-before','before','after','restored','object-review','object-review-exact'} or relative.parts[0].startswith('rgn-enum-')
            if args.check_source:
                assert not (root/'build/enum-contracts-20261025'/relative).exists()
        else:
            assert any(row['path'].startswith(p+'/') for p in receipt['roots'])
            assert all(p.startswith('/tmp/rgn-enum-') and '..' not in Path(p).parts for p in receipt['roots'])
    assert extra==1
print('Verified five categories:25baseline diagnostics/4qualified casts,5strict consumers,4recovered warnings/real checker control,36UBSan conversions,43contracts+FFM,2identical Native archives;10baseline fixtures remain.')
