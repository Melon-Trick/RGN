"""Verify retained tracking-contract evidence only; no native/timing replay."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import struct
import xml.etree.ElementTree as ET
import zipfile
from io import BytesIO
parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');args=parser.parse_args()
folder=Path(__file__).resolve().parent;root=folder.parents[3]
q=json.loads((folder/'qualification.json').read_text());archive=folder/'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest()==q['archive_sha256']
def decoded(data,frames):
    # The Windows CRT serialized this observer's stdout with CRLF translation.
    # Preserve that original stream; normalize only for this explicit word schema.
    expected=8+64*36+frames*108+512*104
    result=data if len(data)==expected else data.replace(b'\r\n',b'\n')
    assert len(result)==expected
    words=struct.unpack('<'+'I'*(len(result)//4),result);at=2
    for case in range(64):
        assert words[at]==2;at+=6;count=0
        while words[at]==1:
            at+=1;command=words[at:at+26];at+=26;count+=1
            assert command[24] in (0,1) and command[25] in (0,1)
        assert words[at:at+3]==(0,1,count);at+=3
        assert command[24:26]==(1,1)
    for case in range(512):
        assert words[at]==3;at+=4;motion=words[at:at+22];at+=22
        assert all(v in (0,1) for v in motion[19:22])
    assert at==len(words)
    return result
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    raw=z.read('MANIFEST.json');assert hashlib.sha256(raw).hexdigest()==q['retention']['manifest_sha256']
    manifest=json.loads(raw);assert len(manifest)==q['retention']['file_count']
    assert sum(e['bytes'] for e in manifest)==q['retention']['logical_bytes']
    for item in manifest:
        data=z.read(item['path']);assert len(data)==item['bytes'] and hashlib.sha256(data).hexdigest()==item['sha256']
    for path in q['reports'].values():
        report=json.loads(z.read(path));assert report['passed'] and len(report['selected_tests'])==2
        xml=ET.fromstring(z.read(path.replace('regression.json','tests.xml')))
        tests={t.attrib['name']:t for t in xml.findall('.//testcase')}
        assert set(tests)=={'rgn.path-following','rgn.movement-controller'}
        assert all(all(t.find(tag) is None for tag in ['failure','error','skipped']) for t in tests.values())
        assert 'prepared_curve_tracking_variants=192' in ''.join(tests['rgn.path-following'].itertext())
        assert 'prepared_tracking_intent_variants=384' in ''.join(tests['rgn.path-following'].itertext())
    for system in ['windows','linux']:
        values=[]
        for phase in ['before','after']:
            prefix=phase+'-'+system+'/'
            result=json.loads(z.read(prefix+'result.json'));assert all(r['exit_code']==0 for r in result['runs'])
            with zipfile.ZipFile(BytesIO(z.read(prefix+'commands.zip'))) as inner:data=inner.read('commands.bin')
            assert hashlib.sha256(data).hexdigest()==result['command_sha256']
            rows=z.read(prefix+'journeys.log').decode().splitlines();assert len(rows)==64
            frames=sum(int(re.search(r'frames=(\d+)',row)[1]) for row in rows);assert frames==17922
            assert all('terminal=1' in row for row in rows)
            actual=decoded(data,frames);assert hashlib.sha256(actual).hexdigest()==q['comparison'][system]['decoded_sha256']
            assert list(struct.unpack('<II',actual[:8]))==q['comparison'][system]['sizeof_follower_controller']
            values.append((result['source_sha256'],data))
        assert values[0]==values[1]
    review=json.loads(z.read('final-linux/result.json'));assert all(r['exit_code']==0 for r in review['runs'])
    assert sum(r['name'].endswith('-strict') for r in review['runs'])==3
    memory=z.read('final-linux/memory.stderr').decode()
    assert all(s in memory for s in [f"{q['memory_allocations']:,} allocs, {q['memory_allocations']:,} frees",'in use at exit: 0 bytes','ERROR SUMMARY: 0 errors'])
    bench=json.loads(z.read('benchmark/regression.json'));assert bench['passed']
    assert set(bench['binary_controls'])=={'navigation-engine','avoidance','path-following'}
    assert bench['binary_controls']['path-following']['identical'] and not bench['binary_controls']['path-following']['remeasured']
    assert set(bench['benchmarks'])=={'navigation-engine','avoidance'}
    assert bench['inputs']['candidate_sdk_sha256']==review['sdk_sha256']
    for b in bench['benchmarks'].values():
        assert b['timing']['passed'] and b['timing']['reference_control']['passed']
        assert all(len(v)==8 for v in b['samples'].values())
    assert json.loads(z.read('public-surface.json'))['exit_code']==0
    assert json.loads(z.read('configure-linux/result.json'))['passed']
    assert json.loads(z.read('extraction-equivalence.json'))['equivalent']
    cognitive=json.loads(z.read('cognitive/result.json'));assert cognitive['threshold']==25 and cognitive['runs'][0]['exit_code']==0
    inherited=json.loads(z.read('cognitive-parent/result.json'));assert inherited['expected_inherited_only'] and inherited['complexity']==59 and inherited['new_functions_below_threshold']
    for name,sha in q['source_sha256'].items():
        assert hashlib.sha256(z.read('sources/after/'+name)).hexdigest()==sha
if args.check_source:
    for name,sha in q['source_sha256'].items():
        assert hashlib.sha256((root/name).read_bytes().replace(b'\r\n',b'\n')).hexdigest()==sha,name
receipt=folder/'cleanup.json'
if receipt.exists():
    c=json.loads(receipt.read_text());assert c['archive_sha256']==q['archive_sha256']
    assert c['removed_bytes']==q['retention']['logical_bytes'] and c['removed_files']==q['retention']['file_count']
print('Verified: ownership extraction;192 curve/384 discrete preparations and two direct tests per OS,64 complete journeys/17922 commands/512 public observations bit-identical per OS; strict3/memory, two controlled benchmarks and identical follower ELF. Moving-preview debt stays open.')
