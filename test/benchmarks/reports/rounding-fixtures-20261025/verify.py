"""Verify scoped floating-state ownership without changing numerical fixtures."""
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
assert len(q['categories'])==4
assert digest((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
with ZipFile(folder/'evidence.zip') as archive:
    assert set(archive.namelist())==set(q['members']) and len(archive.namelist())==len(q['members'])
    raw={n:archive.read(n) for n in archive.namelist()}
for name,item in q['members'].items():
    assert len(raw[name])==item['bytes'] and digest(raw[name])==item['sha256']
before=json.loads(raw['before.json'])
findings=json.loads(raw['original-findings.json'])
assert len(findings)==q['baseline_fixtures']==3
assert sum(len(r['diagnostics']) for r in findings)==q['baseline_diagnostics']==9
for row in findings:
    log=raw['original-logs/%04d.txt'%row['index']].decode()
    assert all(d['message'] in log for d in row['diagnostics'])
def calculation_lines(data):
    text=data.replace(b'\r\n',b'\n').decode()
    text=text.replace('namespace rgn_test {\nvoid spatialPressureContracts();\n}\n','')
    comments={'// This stack scope exclusively restores the saved environment and errno.',
              '// A saved thread rounding mode belongs to this lexical scope.'}
    return [s.strip() for s in text.splitlines() if s.strip() and not s.startswith('#include ')
            and s.strip() not in comments and not re.fullmatch(r'\s*(?:FloatingEnvironment|RoundingScope|RoundingRestore).* = delete;',s)]
for name,sha in q['sources'].items():
    data=raw['sources/after/'+name]
    assert digest(data)==sha
    if name in before['sources']:
        old=raw['sources/before/'+name]
        assert digest(old)==before['sources'][name]
        assert calculation_lines(old)==calculation_lines(data),name
    else:
        assert name=='native/tests/include/spatial_pressure_contract_tests.h'
        assert b'void spatialPressureContracts();' in data and data.count(b'void ')==1
        assert b'namespace rgn_test {' in data and b'Floating status flags have no restoration contract' in data
    if args.check_source:
        assert (root/name).read_bytes().replace(b'\r\n',b'\n')==data.replace(b'\r\n',b'\n')
for name,guard,count in [('cbs_spatial_bounds_tests.cpp','FloatingEnvironment',4),
                         ('float_lattice_tests.cpp','RoundingScope',4),
                         ('spatial_pressure_contract_tests.cpp','RoundingRestore',4)]:
    data=raw['sources/after/native/tests/'+name].decode()
    assert len([s for s in data.splitlines() if guard in s and '= delete;' in s])==count
for name in ['cbs_occupancy_tests.cpp','spatial_pressure_contract_tests.cpp']:
    data=raw['sources/after/native/tests/'+name].decode()
    assert '#include "spatial_pressure_contract_tests.h"' in data
    assert 'static void spatialPressureContracts' not in data
review=json.loads(raw[q['strict_report']])
assert review['passed'] and len(review['rows'])==4
prefix=str(Path(q['strict_report']).parent).replace('\\','/')+'/'
for index,row in enumerate(review['rows']):
    assert row['exit']==0 and row['sha256']==q['sources'][row['source']]
    assert not raw[prefix+f'{index}.log']
expected={'rgn.float-lattice','rgn.cbs-occupancy','rgn.cbs-spatial-bounds'}
assert len(q['feedback'])==4
assert {(r['host'],r['phase']) for r in q['feedback']}=={(h,p) for h in ['windows','linux'] for p in ['before','after']}
for row in q['feedback']:
    run=json.loads(raw[row['report']])
    assert run['passed'] and not run['selection']['java'] and not run['publication']
    assert set(run['selected_tests'])==expected
    assert all(s['exit_code']==0 and s['passed'] for s in run['stages'])
    prefix=str(Path(row['report']).parent).replace('\\','/')+'/'
    xml=ET.fromstring(raw[prefix+'tests.xml'])
    assert len(xml.findall('.//testcase'))==3 and {r.attrib['name'] for r in xml.findall('.//testcase')}==expected
    assert not xml.findall('.//failure') and not xml.findall('.//error') and not xml.findall('.//skipped')
old=json.loads(raw['objects-before.json'])
new=json.loads(raw['objects-after.json'])
assert old==new and len(new)==q['identical_objects']==8
assert len(before['libraries'])==q['identical_libraries']==4
if args.check_build:
    for item in new+before['libraries']:
        assert digest((root/item['path']).read_bytes())==item['sha256']
assert len(before['guards']['public_headers'])==193 and len(before['guards']['configuration'])==3
if args.check_source:
    for group in ['public_headers','configuration']:
        for name,sha in before['guards'][group].items():
            assert digest((root/name).read_bytes())==sha
assert q['remaining_baseline_fixtures']==16-3==13
assert q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
for host in ['windows','linux']:
    log=raw['last-test-'+host+'.log'].decode(errors='replace')
    for token in ['ordered_stream_cases=3344 rounding_modes=4 early_stops_and_exceptions=passed',
                  'binary_and_fenv_gaps=200112 normal_steps=800432 closest_segment_models=150000',
                  'joint_regressions=18 integer_identity_and_contacts=35937 extreme_float_checks=12 payload_bytes=72']:
        assert token in log,(host,token)
assert set(q['retirement'])=={'windows','linux'}
for host,item in q['retirement'].items():
    packed=(folder/item['file']).read_bytes()
    assert digest(packed)==item['sha256']
    receipt=json.loads(lzma.decompress(packed))
    assert receipt['removed'] and receipt['host']==host
    assert receipt['bytes']==item['bytes']==sum(r['bytes'] for r in receipt['files'])
    assert len(receipt['files'])==item['files']==len({r['path'] for r in receipt['files']})
    for row in receipt['files']:
        data=raw[row['archive_member']]
        assert len(data)==row['bytes'] and digest(data)==row['sha256']
        if host=='windows':
            relative=Path(row['path'].replace('\\','/'))
            assert not relative.is_absolute() and '..' not in relative.parts
            assert relative.parts[0] in {'receipt-input','source-before','before','after'} or relative.parts[0].startswith('rgn-rounding-strict-')
            if args.check_source:
                assert not (root/'build/rounding-fixtures-20261025'/relative).exists()
        else:
            assert any(row['path'].startswith(p+'/') for p in receipt['roots'])
            assert all(p.startswith('/tmp/rgn-rounding-') and '..' not in Path(p).parts for p in receipt['roots'])
print('Verified four categories:3guard contracts/shared declaration,9baseline diagnostics,4strict sources,12Native contract passes,8identical objects/4libraries;13baseline fixtures remain.')
