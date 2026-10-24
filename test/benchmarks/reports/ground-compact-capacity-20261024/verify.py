"""Verify the retained layered Ground capacity qualification."""
import argparse,hashlib,io,json,re,tarfile,zipfile
import xml.etree.ElementTree as ET
from pathlib import Path

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--check-source',action='store_true');args=p.parse_args();here=Path(__file__).resolve().parent;d=json.loads((here/'qualification.json').read_text(encoding='utf-8'))
 assert d['reference_commit']=='432fb82651b139d76e6fcbcb3d0154519aaa9b50'
 with zipfile.ZipFile(here/'evidence.zip') as z:
  assert set(z.namelist())==set(d['archive_manifest'])
  for n,h in d['archive_manifest'].items():assert hashlib.sha256(z.read(n)).hexdigest()==h,n
  corpus=tarfile.open(fileobj=io.BytesIO(z.read('corpus-evidence.tar.xz')),mode='r:xz');assert {x.name for x in corpus.getmembers()}==set(d['corpus_manifest'])
  for n,h in d['corpus_manifest'].items():assert hashlib.sha256(corpus.extractfile(n).read()).hexdigest()==h,n
  def raw(n):return z.read(n) if n in d['archive_manifest'] else corpus.extractfile(n).read()
  def read(n):return json.loads(raw(n))
  for n in d['development_reports']:
   gate=read(n);assert gate['passed'],n
   expected=5 if gate['selection']['java'] else 16
   assert gate['tests']==expected and len(gate['selected_tests'])==expected
   tests=list(ET.fromstring(raw(str(Path(n).parent/'tests.xml').replace('\\','/'))).iter('testcase'))
   assert sorted(x.attrib['name'] for x in tests)==sorted(gate['selected_tests'])
   assert all(not any(x.find(k) is not None for k in ['failure','error','skipped']) for x in tests)
   if gate['selection']['java']:
    assert gate['publication']
    command=next(x['command'] for x in gate['stages'] if x['name']=='java')
    assert all(x in command for x in ['check','nativeTest','build','verifyPublication'])
  assert len(d['development_reports'])==4
  for system in ['windows','linux']:
   layout=read('timer-layout-'+system+'/qualification.json');assert layout['passed'] and layout['rows'][0]['values']==layout['rows'][1]['values'] and len(layout['rows'][0]['values'])==34
   log=raw('red-public-'+system+'/probe.log');assert b'floor_count=64 public_status=0 polygons=63 published=1' in log and b'spans=256 accepted=1 stored_count=0 total=256' in log
   links=raw('red-connected-'+system+'/probe.log');assert b'adjacent_count=64 accepted=1 encoded_connections=63' in links
  source=read('source-qualification.json');assert source['core_prefix_preserved_except_unused_assertions_include'] and source['moved_license_notice_preserved'] and not source['public_header_schema_delta'];assert source['retired_unchecked_count_has_no_current_consumer'] and not raw('discovery-after.log').strip()
  name='native/src/navigation/ground/build/ground_builder.cpp';old=raw('before/'+name).decode().replace('\r\n','\n');now=raw('final-sources/'+name).decode().replace('\r\n','\n');expected=old[:old.index('int rgnGroundBuildGetHeightFieldSpanCount(')].replace('#include "ground_builder_assertions.h"\n','').rstrip()+'\n';assert now==expected
  assert read('row-reference/qualification.json')['exit']==99 and b'Invalid write' in raw('row-reference/memcheck.log')
  reviewed=read('final-review/qualification.json');assert len(reviewed)==7 and all(x['exit']==0 for x in reviewed)
  memory=read('memory/qualification.json');assert memory['passed'] and all(x['exit']==0 for x in memory['rows']) and sum(x['phase']=='compile' for x in memory['rows'])==3
  log=raw('memory/memcheck.log');assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes' in log
  compared=read('corpus-identity-review.json');assert len(compared)==6 and sum(x['pairs'] for x in compared)==208 and all(x['stdout_identical'] and not x['collisions'] and not x['unreviewed_differences'] for x in compared)
  for name,row in read('corpus-windows-final/reference-provenance.json').items():
   assert row['from'].startswith('corpus-windows/')
   assert hashlib.sha256(raw('corpus-windows-final/'+name)).hexdigest()==row['sha256']
   assert raw(row['from'])==raw('corpus-windows-final/'+name)
  selected=read('selected-corpus-linux.json');assert selected['producer_manifest']==d['source_manifest']
  gate=read(d['benchmark_report']);assert gate['passed'] and len(gate['rows'])==21 and not gate['failures'];assert all(x['timing']['passed'] for x in gate['benchmarks'].values())
  choice=read('selected-benchmark-report.json');initial=read(choice['initial_failed_report']);replay=read(choice['targeted_replay']);assert not initial['passed'] and replay['passed'];assert initial['native_archives']==gate['native_archives'] and choice['same_binaries'] and not choice['thresholds_changed']
  for path in read('visual-captures.json').values():assert all(x>0 for x in read(path)['timings_ms'].values())
 if args.check_source:
  root=next(p for p in here.parents if (p/'native').is_dir())
  for n,h in d['source_manifest'].items():assert hashlib.sha256((root/n).read_bytes()).hexdigest()==h,n
 print('Verified: counter/connection refusals, reference heap defect, current memory,42 contracts,208 paired captures and21 benchmark gates; global debts remain open.')
if __name__=='__main__':main()
