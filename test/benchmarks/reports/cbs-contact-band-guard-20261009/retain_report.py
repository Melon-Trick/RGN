from pathlib import Path
import csv
import hashlib
import json
import shutil
import sys

root=Path.cwd();folder=root/'build/cbs-contact-band-guard-20261009'
report=root/'test/benchmarks/reports/cbs-contact-band-guard-20261009';report.mkdir(parents=True,exist_ok=True)
sys.path.insert(0,str(root/'tools/test'))
from regression.core import compare_metrics
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def csv_rows(path):
 with path.open() as stream:return list(csv.DictReader(stream))
aliases=[];deltas=[]
for mode in ('configured','ees'):
 source=root/'test/benchmarks/reports/cbs-closed-departure-20261009'/(mode+'.csv')
 current=folder/(mode+'.csv');before=csv_rows(source);after=csv_rows(current)
 sparse=[]
 for index,(a,b) in enumerate(zip(before,after,strict=True)):
  compare_metrics(a,b,{'timing_pattern':'$^','resource_pattern':'^(minimal_work|optimized_work)$'})
  fields={k:{'before':a[k],'after':b[k]} for k in a if a[k]!=b[k]}
  if fields:
   assert set(fields)<= {'minimal_work','optimized_work'}
   sparse.append({'row':index,'key':{k:a[k] for k in ('trial','routes','variant','factor')},'fields':fields})
 reconstructed=[dict(r) for r in before]
 for delta in sparse:
  for key,value in delta['fields'].items():reconstructed[delta['row']][key]=value['after']
 assert reconstructed==after
 deltas.append({'mode':mode,'deltas':sparse})
 aliases.append({'mode':mode,'retained_reference':str(source.relative_to(root)),
                 'reference_sha256':digest(source),'current_sha256':digest(current),
                 'current_reconstructed_exactly':True,'rows':3456})
 shutil.copy2(folder/(mode+'-corpus.log'),report/(mode+'-corpus.log'))
(report/'corpus-work-deltas.json').write_text(json.dumps(deltas,indent=2)+'\n')
(report/'corpus-aliases.json').write_text(json.dumps(aliases,indent=2)+'\n')
large=[];plot=[]
for mode in ('bounded','ees'):
 baseline=json.loads((root/'test/benchmarks/reports/cbs-closed-departure-20261009'/(mode+'-large/summary.json')).read_text())
 current=json.loads((folder/(mode+'-large/summary.json')).read_text())
 assert len(baseline)==len(current)==10
 runs=[]
 for a,b in zip(baseline,current,strict=True):
  assert a['name']==b['name'] and a['caps']==b['caps'] and a['source_sha256']==b['source_sha256']
  assert a['passed']==b['passed'] and b['safety_passed'] and a['arrived']==b['arrived']
  checked=compare_metrics({k:str(v) for k,v in a['catalog'].items()},
                          {k:str(v) for k,v in b['catalog'].items()},{'timing_pattern':'$^','resource_pattern':'^expansions$'})
  item={k:b[k] for k in ('name','source_sha256','caps','passed','actors','arrived','catalog','safety_passed')}
  item.update(mode=mode,catalog_metrics_checked=checked,before_work=a['catalog']['expansions'],
              raw_report_sha256=digest(folder/(mode+'-large')/b['name']/'report.json'))
  large.append(item)
  if b['name'].startswith('catalog-24-volume-True'):
   label=b['name'].replace('catalog-24-volume-True','Standard').replace('-mixed',' · gabarits').replace('-order',' · ordre').replace('-transform',' · repère')
   runs.append({'name':b['name'],'label':label,
                'baseline':{k:a[k] for k in ('navigation','arrived','catalog')},
                'candidate':{k:b[k] for k in ('navigation','arrived','catalog')}})
 shutil.copy2(folder/(mode+'-large/receipt.json'),report/(mode+'-large-receipt.json'))
 plot.append({'name':'Borné 1,25' if mode=='bounded' else 'EES 1,25','runs':runs})
(report/'large-measurements.json').write_text(json.dumps(large,indent=2)+'\n')
(report/'large-plot.json').write_text(json.dumps(plot,indent=2)+'\n')
for name in ('red-compile.log','red-run.log','green-compile.log','green-run.log','final-sanitizers.log','final-tidy.log','tidy-rejected.log','corpus-receipt.json','red_green.py','compare_corpus.py','retain_report.py'):
 shutil.copy2(folder/name,report/name)
shutil.copy2(folder/'reference/rgn/planning/coordination/reservation_contact_band.h',report/'reference-contact-band.h.txt')
for path in (root/'native/internal/rgn/planning/coordination/reservation_contact_band.h',root/'native/tests/cbs_contact_band_tests.cpp'):
 shutil.copy2(path,report/(path.name+'.txt'))
for kind,path in (('cbs',folder/'final-cbs/20261009-194804-b16bb5ff'),
                  ('coordination',folder/'coordination/20261009-194906-01508b44')):
 target=report/kind;target.mkdir(exist_ok=True)
 for name in ('regression.json','tests.log','tests.xml','java.log','build.log'):
  if (path/name).exists():shutil.copy2(path/name,target/name)
receipt={'passed':True,'cached_probe_states':19683,'blocked_states':8286,'cbs_CTest':25,'coordination_CTest':41,
 'Java_FFM_and_publication_evidence':'../java-cbs-transport-20261009/README.md',
 'corpus_metrics_checked':103680,'large_metrics_checked':200,'large_non_work_metrics_exact':True,'large_replays':20,'bounded_passed':10,'ees_passed':7,
 'CPU_qualification':False,'process_memory_qualification':False,'memory_storage_added':False,
 'final_source_sha256':{str(p.relative_to(root)):digest(p) for p in (root/'native/internal/rgn/planning/coordination/reservation_contact_band.h',root/'native/tests/cbs_contact_band_tests.cpp')},
 'final_archive_sha256':digest(root/'build/Windows/editor/native/librgn_native.a'),
 'final_runner_sha256':digest(root/'build/Windows/editor/tools/editor/rgn.editor-report.exe')}
(report/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
print('Two 3456-row and twenty large resource gates passed; non-work values exact, no work increase, no duplicate corpus CSVs')
