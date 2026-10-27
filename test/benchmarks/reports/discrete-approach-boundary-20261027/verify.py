"""Check retained component evidence; never reclassify the open Recast stalls."""
from pathlib import Path
from io import BytesIO
import argparse
import hashlib
import json
import math
import re
import struct
import xml.etree.ElementTree as ET
import zipfile

parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');args=parser.parse_args()
folder=Path(__file__).resolve().parent;root=folder.parents[3]
q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'));archive=folder/'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest()==q['archive_sha256']
def observed(z,prefix):
    result=json.loads(z.read(prefix+'/result.json'));assert all(r['exit_code']==0 for r in result['runs'])
    with zipfile.ZipFile(BytesIO(z.read(prefix+'/commands.zip'))) as inner:data=inner.read('commands.bin')
    assert hashlib.sha256(data).hexdigest()==result['command_sha256']
    rows=z.read(prefix+'/journeys.log').decode().splitlines();assert len(rows)==64
    frames=sum(int(re.search(r'frames=(\d+)',r)[1]) for r in rows);assert all('terminal=1' in r for r in rows)
    expected=8+64*36+frames*108+512*104
    raw=data if len(data)==expected else data.replace(b'\r\n',b'\n');assert len(raw)==expected
    words=struct.unpack('<'+'I'*(len(raw)//4),raw);at=2;cases={}
    for _ in range(64):
        assert words[at]==2;key=words[at+1:at+6];at+=6;start=at;count=0
        while words[at]==1:
            fields=words[at+1:at+27];assert fields[24]==1 and fields[25] in (0,1)
            assert all(map(math.isfinite,struct.unpack('<23f',struct.pack('<23I',*fields[:23]))))
            at+=27;count+=1
        assert words[at:at+3]==(0,1,count) and fields[25]==1;at+=3
        cases[key]=raw[start*4:at*4]
    suffix=raw[at*4:];assert len(suffix)==512*104
    for _ in range(512):assert words[at]==3;at+=26
    assert at==len(words)
    return result,raw[:8],cases,suffix,frames

with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    raw=z.read('MANIFEST.json');assert hashlib.sha256(raw).hexdigest()==q['retention']['manifest_sha256']
    manifest=json.loads(raw);assert len(manifest)==q['retention']['file_count']
    assert sum(e['bytes'] for e in manifest)==q['retention']['logical_bytes']
    for e in manifest:
        data=z.read(e['path']);assert len(data)==e['bytes'] and hashlib.sha256(data).hexdigest()==e['sha256']
    for path in q['reports'].values():
        r=json.loads(z.read(path));assert r['passed'] and len(r['selected_tests'])==3
        tests=ET.fromstring(z.read(path.replace('regression.json','tests.xml'))).findall('.//testcase')
        assert {t.attrib['name'] for t in tests}=={'rgn.path-following','rgn.movement-controller','rgn.controller-lookahead'}
        assert all(all(t.find(tag) is None for tag in ['failure','error','skipped']) for t in tests)
        text=''.join(''.join(t.itertext()) for t in tests)
        assert all(s in text for s in ['anchored_approach_variants=216','prepared_tracking_intent_variants=384',
            'prepared_curve_tracking_variants=192','anchored_approach_journeys=576','physical_lookahead_journeys=96'])
    red=json.loads(z.read(q['red_windows']));assert not red['passed']
    assert 'clear moving preview must not throttle' in z.read(q['red_windows'].replace('regression.json','tests.log')).decode()
    assert json.loads(z.read('frontier-red/result.json'))['expected_failure']
    for host,c in q['comparison'].items():
        a=observed(z,'before-'+host);b=observed(z,'after-'+host)
        assert a[0]['source_sha256']==b[0]['source_sha256'] and a[1]==b[1] and a[3]==b[3]
        assert list(struct.unpack('<II',b[1]))==[360,752]
        assert [a[4],b[4]]==c['command_frames_before_after']==[17922,12142]
        assert len([k for k in a[2] if k[1]==1 and a[2][k]==b[2][k]])==32
        assert sum(a[2][k]!=b[2][k] for k in a[2] if k[1]==0)==24
        assert hashlib.sha256(b[3]).hexdigest()==c['public_queries_sha256']
        physical=json.loads(z.read('journeys-after-'+host+'/result.json'));assert all(r['exit_code']==0 for r in physical['runs'])
        with zipfile.ZipFile(BytesIO(z.read('journeys-after-'+host+'/commands.zip'))) as inner:rows=inner.read('commands.bin').decode().splitlines()
        assert len(rows)==144 and all('terminal=1 ' in r for r in rows)
        assert all(float(re.search(r'cruise_min=([^ ]+)',r)[1])==2 for r in rows if 'shape=0 ' in r)
    review=json.loads(z.read('final-linux/result.json'));assert all(r['exit_code']==0 for r in review['runs'])
    assert sum(r['name'].endswith('-strict') for r in review['runs'])==4
    memory=z.read('final-linux/memory.stderr').decode()
    assert all(s in memory for s in ['5,635 allocs, 5,635 frees','12,923,590 bytes allocated','in use at exit: 0 bytes','ERROR SUMMARY: 0 errors'])
    bench=json.loads(z.read('benchmark/regression.json'));assert bench['passed'] and set(bench['benchmarks'])=={'path-following','navigation-engine','avoidance'}
    assert bench['inputs']['candidate_sdk_sha256']==review['sdk_sha256']
    for r in bench['benchmarks'].values():
        assert r['timing']['passed'] and r['timing']['reference_control']['passed']
        assert all(len(v)==8 for v in r['samples'].values())
    parent=json.loads(z.read('legacy-recast-linux/result.json'))['journeys']
    for host in ['windows','linux']:
        r=json.loads(z.read('recast-'+host+'/result.json'));assert not r['passed'] and r['journeys']==parent
        assert sum(j['state']==5 for j in r['journeys'])==2
    for phase in [0,1]:
        observation=json.loads(z.read(f'recast-stall-capture-windows/stall-phase{phase}-query31-observation.json'))
        assert observation['velocity']==observation['acceleration']==[0,0,0] and observation['segment']==1 and observation['curve']==0
    for suffix,label in [('observation','post-action-observation.json'),('leaf','post-action-leaf.json')]:
        assert (folder/label).read_bytes()==z.read('recast-stall-capture-windows/stall-phase0-query31-'+suffix+'.json')
    cognitive=json.loads(z.read('cognitive/result.json'))['runs']
    assert {r['label']:r['diagnostics'] for r in cognitive}=={'following':[['prepareTracking','105']],
        'tests':[['semanticBoundaryRefusals','59']],'physical':[],'parent':[['follow','99']]}
    api=json.loads(z.read('public-surface.json'));assert api['exit_code']==0 and api['public_signatures_equal'] and api['retained_fields_equal']
    image=json.loads(z.read('visual-inspection.json'));assert image['inspected']
    assert hashlib.sha256((folder/'speeds.png').read_bytes()).hexdigest()==image['output_sha256']
    for name,sha in q['source_sha256'].items():assert hashlib.sha256(z.read('sources/after/'+name)).hexdigest()==sha
if args.check_source:
    for name,sha in q['source_sha256'].items():assert hashlib.sha256((root/name).read_bytes().replace(b'\r\n',b'\n')).hexdigest()==sha,name
receipt=folder/'cleanup.json'
if receipt.exists():
    r=json.loads(receipt.read_text(encoding='utf-8'));assert r['archive_sha256']==q['archive_sha256']
    assert r['removed_bytes']==q['retention']['logical_bytes'] and r['removed_files']==q['retention']['file_count']
print('Verified component:216 variants/two fixed frontiers,576+96 physical journeys,three direct tests per OS;strict4/memory/three benchmarks. Recast remains2/4 with two post-acknowledgement stalls; no global closure.')
