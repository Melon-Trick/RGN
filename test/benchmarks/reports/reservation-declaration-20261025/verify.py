"""Verify the shared test declaration and unchanged reservation geometry traces."""
from pathlib import Path
import argparse
import csv
import hashlib
import io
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
def body(data):return [s for s in data.decode().replace('\r\n','\n').splitlines() if s.strip() and not s.lstrip().startswith(('#include','//')) and s!='void reservationWaitGeometryTests();']
for name,sha in q['sources'].items():
    old,new=(raw['sources/'+role+'/'+name] for role in ['before','after'])
    assert digest(old)==before['sources'][name] and digest(new)==sha and body(old)==body(new)
    assert old.count(b'NOLINT')==new.count(b'NOLINT')
    assert new.count(b'#include "reservation_wait_geometry_tests.h"')==1
    lines=old.decode().replace('\r\n','\n').splitlines(keepends=True)
    for edit in reversed(changes[name]):
        assert ''.join(lines[edit['start']:edit['end']])==edit['before']
        lines[edit['start']:edit['end']]=edit['after'].splitlines(keepends=True)
    assert ''.join(lines)==new.decode().replace('\r\n','\n')
    if args.check_source:assert (root/name).read_bytes().replace(b'\r\n',b'\n')==new.replace(b'\r\n',b'\n')
assert len(q['headers'])==1
for name,sha in q['headers'].items():
    header=raw['headers/'+name];assert digest(header)==sha
    assert header.startswith(b'#pragma once\n') and header.count(b'void reservationWaitGeometryTests();')==1
    if args.check_source:assert (root/name).read_bytes().replace(b'\r\n',b'\n')==header.replace(b'\r\n',b'\n')
caller=raw['sources/after/native/tests/reservation_execution_tests.cpp']
assert b'void reservationWaitGeometryTests();' not in caller and caller.count(b'reservationWaitGeometryTests();')==1
findings=json.loads(raw['original-findings.json'])
assert len(findings)==q['baseline_fixtures']==1 and len(findings[0]['diagnostics'])==q['baseline_diagnostics']==5
assert all(d['message'] in raw['original-logs/%04d.txt'%findings[0]['index']].decode() for d in findings[0]['diagnostics'])
strict=json.loads(raw[q['strict_report']]);prefix=str(Path(q['strict_report']).parent).replace('\\','/')+'/'
assert strict['passed'] and len(strict['rows'])==2
for i,row in enumerate(strict['rows']):assert row['exit']==0 and row['sha256']==q['sources'][row['source']] and not raw[prefix+f'{i}.log']
expected={'rgn.reservation-execution'}
assert len(q['feedback'])==4 and {(r['phase'],r['host']) for r in q['feedback']}=={(p,h) for p in ['before','after'] for h in ['windows','linux']}
for row in q['feedback']:
    run=json.loads(raw[row['report']]);prefix=str(Path(row['report']).parent).replace('\\','/')+'/'
    assert run['passed'] and not run['selection']['java'] and set(run['selected_tests'])==expected
    assert all(s['passed'] and s['exit_code']==0 for s in run['stages'])
    xml=ET.fromstring(raw[prefix+'tests.xml']);tests=xml.findall('.//testcase')
    assert len(tests)==1 and {c.attrib['name'] for c in tests}==expected
    assert not any(xml.findall('.//'+tag) for tag in ['error','failure','skipped'])
    log='runs/'+row['phase']+'/last-test.log' if row['host']=='windows' else '/'.join(Path(row['report']).parts[:3])+'/last-test.log'
    text=raw[log].decode().replace('\r\n','\n')
    values=dict(re.findall(r'\d+/\d+ Test: (\S+)\n.*?\nOutput:\n-+\n(.*?)<end of output>',text,re.S))
    assert values=={'rgn.reservation-execution':'physical_schedule_steps=153\nreserved_flight_steps=153\nreservation_wait_geometry_variants=72\n'}
traces={}
for phase in ['before','after']:
    rows=json.loads(raw['runs/'+phase+'/csv.json']);assert len(rows)==2 and {r['host'] for r in rows}=={'windows','linux'}
    for row in rows:
        data=raw['runs/'+phase+'/'+row['file']];assert len(data)==row['bytes'] and digest(data)==row['sha256']
        parsed=list(csv.reader(io.StringIO(data.decode())))
        assert len(parsed)-1==row['frames']==153 and parsed[0][-1]=='update_us' and len(parsed[0])==16
        assert all(len(r)==16 for r in parsed)
        traces[phase,row['host']]=[r[:-1] for r in parsed]
for host in ['windows','linux']:assert traces['before',host]==traces['after',host]
controls=json.loads(raw[q['controls_report']]);prefix=str(Path(q['controls_report']).parent).replace('\\','/')+'/'
assert controls['passed'] and len(controls['headers'])==len(controls['static_definitions'])==2
errors=re.findall(rb'error:[^\n]+\[([^\]]+)\]',raw[prefix+'unshared.stdout.log']+raw[prefix+'unshared.stderr.log'])
assert controls['unshared']['exit']!=0 and errors==[b'misc-use-internal-linkage,-warnings-as-errors']
for group in ['headers','static_definitions']:assert {r['compiler'] for r in controls[group]}=={'g++','clang++-22'}
for row in controls['headers']:
    tag=row['compiler'].replace('+','p')+'-header';assert row['exit']==0 and not raw[prefix+tag+'.stdout.log'] and not raw[prefix+tag+'.stderr.log']
for row in controls['static_definitions']:
    tag=row['compiler'].replace('+','p')+'-static';log=raw[prefix+tag+'.stdout.log']+raw[prefix+tag+'.stderr.log']
    assert row['exit']!=0 and b'reservationWaitGeometryTests' in log and b'static' in log and len(re.findall(rb'error:',log))==1
assert json.loads(raw['objects-before.json'])==json.loads(raw['objects-after.json'])
assert len(before['libraries'])==4 and len(before['guards']['public_headers'])==193 and len(before['guards']['configuration'])==3
if args.check_build:
    for row in before['libraries']:assert digest((root/row['path']).read_bytes())==row['sha256']
if args.check_source:
    for group in ['public_headers','configuration']:
        for name,sha in before['guards'][group].items():assert digest((root/name).read_bytes())==sha
assert len(q['categories'])==5 and q['remaining_baseline_fixtures']==2 and q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
assert set(q['retirement'])=={'windows','linux'}
if 'retirement' in q:
    assert set(q['retirement'])=={'windows','linux'}
    for host,item in q['retirement'].items():
        packed=(folder/item['file']).read_bytes();assert digest(packed)==item['sha256']
        receipt=json.loads(lzma.decompress(packed));assert receipt['removed']
        assert receipt['bytes']==item['bytes']==sum(r['bytes'] for r in receipt['files']) and len(receipt['files'])==item['files']
        for row in receipt['files']:
            data=raw[row['archive_member']];assert len(data)==row['bytes'] and digest(data)==row['sha256']
print('Verified:5baseline diagnostics,2strict units,4Native passes/72geometry variants,153physical frames per OS,2standalone header/2static-refusal controls,4identical objects/SDK libraries;2baseline fixtures remain.')
