"""Verify retained evidence only; this does not rerun navigation or broaden its qualification."""
import argparse, csv, hashlib, io, json, tarfile
from pathlib import Path
import xml.etree.ElementTree as ET

parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');args=parser.parse_args()
report=Path(__file__).resolve().parent
q=json.loads((report/'qualification.json').read_text())
packed=(report/'evidence.tar.xz').read_bytes()
assert len(packed)==q['archive_bytes']
assert hashlib.sha256(packed).hexdigest()==q['archive_sha256']
with tarfile.open(fileobj=io.BytesIO(packed),mode='r:xz') as archive:
    def data(name):return archive.extractfile(name).read()
    manifest=json.loads(data('MANIFEST.json'))
    assert {m.name for m in archive.getmembers()}==set(manifest)|{'MANIFEST.json'}
    for name,expected in manifest.items():
        value=data(name)
        assert len(value)==expected['bytes'] and hashlib.sha256(value).hexdigest()==expected['sha256'],name
    for platform in ['windows','linux']:
        receipt=q[platform+'_receipt']
        assert json.loads(data(receipt))['passed']
        cases=ET.fromstring(data(receipt.rsplit('/',1)[0]+'/tests.xml')).iter('testcase')
        names={case.attrib['name'] for case in cases}
        assert names=={'rgn.lab-ground-physics','rgn.lab-procedural-hills'},names
        prefix=q[platform+'_trace_prefix']
        traces=[name for name in manifest if name.startswith(prefix+'/') and name.endswith('-0.csv') and len(Path(name).stem.split('-'))==4]
        assert len(traces)==12
        observations=0
        for name in traces:
            rows=list(csv.DictReader(io.StringIO(data(name).decode())))
            for leg in ['0','1']:
                selected=[row for row in rows if row['leg']==leg]
                arrived=[row for row in selected if row['state']=='5']
                assert len(arrived)==33,(name,leg,len(arrived))
                final=selected[-1]
                assert final['active']=='0'
                assert all(float(final[key])==0 for key in ['vx','vy','vz','ax','ay','az'])
                assert int(final['terrainContacts'])>0
            observations+=len(rows)
        assert observations==q[platform+'_observations'],observations
    assert not json.loads(data(q['original_failure_receipt']))['passed']
    assert json.loads(data('owner/windows-barrier-final.json'))['exit']==1
    linux_receipts=json.loads(data('linux/receipts.json'))
    assert linux_receipts['barrier-witness']['exit']==1
    assert linux_receipts['strict-0']['exit']==0
    assert linux_receipts['strict-1']['exit']==1  # retained pre-fix include diagnostic
    assert json.loads(data('owner/strict-final.json'))=={'0':0,'1':0}
    review=json.loads(data('owner/final-review.json'))
    assert review['preprocessor_bytes_identical']
    assert data('review/preprocess-0.stdout')==data('review/preprocess-1.stdout')
    assert all(review[name]['exit']==0 for name in ['cognitive-0','cognitive-1','graph-ON','graph-OFF'])
    assert all(json.loads(data('owner/legacy-equivalence.json')).values())
if args.check_source:
    repository=report.parents[3]
    for name,expected in q['source_sha256_lf'].items():
        value=(repository/name).read_bytes().replace(b'\r\n',b'\n')
        assert hashlib.sha256(value).hexdigest()==expected,name
print('archive verified; two direct tests per OS, 24 flat journeys per OS; corner and net physical envelopes remain unqualified')
