"""Verify retained evidence for the removal of unused private Ground kernels."""
import argparse,hashlib,json,re,zipfile
from pathlib import Path

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--check-source',action='store_true');a=p.parse_args();here=Path(__file__).resolve().parent;data=json.loads((here/'qualification.json').read_text(encoding='utf-8'))
 assert data['reference_commit']=='d2030cbff1ef7fbab2d5d4f45381b899a661929b'
 with zipfile.ZipFile(here/'evidence.zip') as z:
  assert set(z.namelist())==set(data['archive_manifest'])
  for name,digest in data['archive_manifest'].items(): assert hashlib.sha256(z.read(name)).hexdigest()==digest,name
  def read(name):return json.loads(z.read(name))
  for name in data['development_reports']:assert read(name)['passed'],name
  assert len(data['development_reports'])==6
  source=read('source-qualification.json');assert all(source[x] for x in ['erode_tokens_preserved','license_notice_preserved','lifecycle_outside_removed_set_preserved','preserved_active_layers_strategy'])
  assert not read('source-footprint.json')['public_header_schema_diff'] and read('source-footprint.json')['net_removed_lines']==1285
  assert read('format-check.json')['whole_file_matches']
  for system in ['windows','linux']:
   layout=read('timer-layout-'+system+'/qualification.json');assert layout['passed']
   assert layout['rows'][0]['values']==layout['rows'][1]['values'] and len(layout['rows'][0]['values'])==34
   simulations=read('simulator-'+system+'/qualification.json');assert len(simulations)==3 and all(x['exit']==0 for x in simulations)
   d=data['footprint'][system];assert len(d['removed_defined_symbols'])==12 and not d['added_defined_symbols'];assert d['text_bytes_removed']>0
  review=read('review/qualification.json');assert len(review)==2 and all(x['exit']==0 for x in review)
  memory=[x for x in read('linux-final/qualification.json') if x['command'][0]=='valgrind'];assert len(memory)==2 and all(x['exit']==0 for x in memory)
  for name in ['ground-erosion','ground-build-configuration']:
   log=z.read('linux-final/'+name+'-memcheck.log');assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes' in log
  registry=read('review-reconciliation.json');assert registry['removed']==7 and registry['remaining_entries_unchanged'] and registry['all_rationales_and_original_scan_date_preserved'] and not registry['global_scan_replayed']
  assert not z.read('after-symbols.log').strip()
  original=read('before/tools/lint/duplication-review.json');final=read('final-sources/tools/lint/duplication-review.json');removed=read('retired-duplication-candidates.json')['candidates']
  assert len(removed)==7 and len(original['candidates'])-len(final['candidates'])==7
  assert all(final[k]==original[k] for k in ['schema','date','decisions'])
  assert final['candidates']==[x for x in original['candidates'] if x not in removed]
  # Independently reproduce the central code-retention proof from source snapshots.
  path='native/src/navigation/ground/build/';old=z.read('before/'+path+'ground_builder_areas.cpp').decode();new=z.read('final-sources/'+path+'ground_builder_erosion.cpp').decode()
  body=old[old.index('bool rgnGroundBuildErodeWalkableArea'):old.index('bool rgnGroundBuildMedianFilterWalkableArea')]
  def tokens(s):return re.findall(r'\S',re.sub(r'//[^\n]*|/\*.*?\*/','',s,flags=re.S))
  assert tokens(body)==tokens(new[new.index('bool rgnGroundBuildErodeWalkableArea'):])
  assert old[:old.index('#include')]==new[:new.index('#include')]
 if a.check_source:
  root=next(parent for parent in here.parents if (parent/'native').is_dir())
  for name,digest in data['source_manifest'].items():assert hashlib.sha256((root/name).read_bytes()).hexdigest()==digest,name
 print('Verified: six gates, retained erosion, timer/layout contracts, private-symbol retirement, simulator and memory; global debts remain open.')
if __name__=='__main__':main()
