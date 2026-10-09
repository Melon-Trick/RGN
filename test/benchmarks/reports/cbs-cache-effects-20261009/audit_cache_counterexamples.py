from pathlib import Path
import csv
import json
import shutil

root=Path.cwd();folder=root/'build/cbs-refinement-ablation-20261009/cache-counterexamples'
report=root/'test/benchmarks/reports/cbs-cache-effects-20261009'
def read_csv(path):
 with path.open() as stream:return list(csv.DictReader(stream))
def key(row):return tuple(row[k] for k in ('trial','routes','variant','factor'))
references=[read_csv(root/'test/benchmarks/reports/cbs-closed-departure-20261009/configured.csv'),read_csv(root/'build/cbs-rank-pruning-20261009/configured.csv')]
logs=[];tables=[]
for mode,reference in zip(('baseline','candidate'),references,strict=True):
 table=read_csv(folder/(mode+'.csv'));assert len(table)==29
 indexed={key(r):r for r in reference}
 assert all(r==indexed[key(r)] for r in table)
 pairs={};focus=None
 log=(folder/(mode+'.log')).read_text(encoding='utf-8')
 assert 'MISMATCH' not in log
 for line in log.splitlines():
  if line.startswith('RGN_CBS_FOCUS'):
   value=json.loads(line.removeprefix('RGN_CBS_FOCUS'))
   focus=(str(value['trial']),str(value['routes']),str(value['variant']),format(value['factor'],'g'))
   pairs[focus]=[]
  elif line.startswith('RGN_CBS_PHASE_PROFILE'):
   value=json.loads(line.removeprefix('RGN_CBS_PHASE_PROFILE'))
   assert [sum(v) for v in value['service_work']]==value['work']
   pairs[focus].append(value)
 assert len(pairs)==29 and all(len(v)==2 for v in pairs.values())
 for row in table:
  for i,prefix in enumerate(('minimal','optimized')):
   assert sum(pairs[key(row)][i]['work'])==int(row[prefix+'_work'])
 logs.append(pairs);tables.append(table)
rows=[]
for old,new in zip(tables[0],tables[1],strict=True):
 assert key(old)==key(new)
 before=logs[0][key(old)][1];after=logs[1][key(old)][1]
 project=lambda e:[{k:v for k,v in x.items() if k!='work'} for x in e]
 assert project(before['expansions'])==project(after['expansions'])
 delta=[b-a for a,b in zip(before['work'],after['work'],strict=True)]
 event_delta=[[b-a for a,b in zip(p,q,strict=True)] for p,q in zip(before['events'],after['events'],strict=True)]
 service_delta=[[b-a for a,b in zip(p,q,strict=True)] for p,q in zip(before['service_work'],after['service_work'],strict=True)]
 rows.append({'key':dict(zip(('trial','routes','variant','factor'),key(old),strict=True)),
              'before':before,'after':after,'work_delta':delta,'events_delta':event_delta,'services_delta':service_delta,
              'partition_path_exact':True,'total_work_delta':sum(delta)})
assert sum(r['total_work_delta']>0 for r in rows)==28
report.mkdir(exist_ok=True)
(report/'counterexamples.json').write_text(json.dumps(rows,indent=2)+'\n')
target=report/'counterexamples';target.mkdir(exist_ok=True)
for name in ('baseline.csv','candidate.csv','baseline.log','candidate.log','compile.log','link.log','inputs.json'):
 shutil.copy2(folder/name,target/name)
shutil.copy2(folder/'cbs_minimal_composition_tests.cpp',target/'cbs_minimal_composition_tests.cpp.txt')
shutil.copy2(folder/'include/rgn/motion/control/cbs/conflict_selection/ranked.h',target/'ranked.h.txt')
shutil.copy2(Path(__file__),report/Path(__file__).name)
receipt={'counterexample_controls_passed':True,'pairs':29,'historical_increases_reproduced':28,
         'original_catalog_values_exact':29*15*2,'partition_paths_exact':29,'production_changed':False,
         'CPU_qualification':False,'timing_qualification':False}
(report/'counterexample-receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
for row in rows:print(row['key'], 'work',row['total_work_delta'],'phases',row['work_delta'],
                     'bound_events',row['events_delta'][2],'assessment_events',row['events_delta'][3])
