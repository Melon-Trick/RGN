from pathlib import Path
import argparse,hashlib,json,zipfile
import xml.etree.ElementTree as ET
parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');args=parser.parse_args();f=Path(__file__).resolve().parent;root=f.parents[3];q=json.loads((f/'qualification.json').read_text());archive=f/'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest()==q['archive_sha256']
parent=f.parent/'retained-approach-frontier-20261027/evidence.zip';assert hashlib.sha256(parent.read_bytes()).hexdigest()==q['parent_archive_sha256']
with zipfile.ZipFile(archive) as z,zipfile.ZipFile(parent) as base:
 assert z.testzip() is None
 manifest=json.loads(z.read('MANIFEST.json'))
 for e in manifest:
  b=z.read(e['path']);assert len(b)==e['bytes'] and hashlib.sha256(b).hexdigest()==e['sha256']
 assert z.read('before.cpp')==base.read('sources/after/native/tests/controller_frontier_tests.cpp')
 for host,path in q['reports'].items():
  d=json.loads(z.read(path));assert d['passed'] and d['selected_tests']==['rgn.controller-frontier']
  cases=ET.fromstring(z.read(path.replace('regression.json','tests.xml'))).findall('.//testcase');assert len(cases)==1 and all(cases[0].find(tag) is None for tag in ['failure','error','skipped'])
  text=''.join(cases[0].itertext());assert 'retained_frontier_variants=96' in text and 'ground_frontier_arrivals=18 braking_prefix_holds=6' in text
  old=json.loads(base.read('recast-windows/result.json' if host=='windows' else 'final-linux/result.json'))['sdk_sha256'];assert old==q['sdk_sha256'][host]
 source=z.read('after.cpp').decode().replace('\r\n','\n').encode();assert hashlib.sha256(source).hexdigest()==q['source_sha256']
 if args.check_source:assert hashlib.sha256((root/'native/tests/controller_frontier_tests.cpp').read_text(encoding='utf-8').encode()).hexdigest()==q['source_sha256']
print('Verified: one direct component per OS; existing recentered arrivals mandatory; production SDKs identical.')
