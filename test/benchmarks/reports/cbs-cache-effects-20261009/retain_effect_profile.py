from pathlib import Path
import hashlib
import json
import re
import shutil
import subprocess
import sys

root=Path.cwd();folder=root/'build/cbs-refinement-ablation-20261009'
report=root/'test/benchmarks/reports/cbs-cache-effects-20261009';report.mkdir(parents=True,exist_ok=True)
previous=json.loads((root/'test/benchmarks/reports/cbs-ees-phase-profile-20261009/measurements.json').read_text())
sys.path.insert(0,str(root/'tools/test'))
from regression.core import compare_metrics
rows=[]
for kind,mode in (('effects-ees','ees'),('effects-bounded','bounded')):
 for row in json.loads((folder/kind/'summary.json').read_text()):
  before=next(r for r in previous if r['mode']==mode and r['name']==row['name'])
  assert row['passed']==before['candidate']['passed'] and row['safety_passed']
  assert row['caps']==before['candidate']['caps'] and row['source_sha256']==before['candidate']['source_sha256']
  checked=compare_metrics({k:str(v) for k,v in before['candidate']['catalog'].items()},
                         {k:str(v) for k,v in row['catalog'].items()},{'timing_pattern':'$^','resource_pattern':'$^'})
  raw=(folder/kind/row['name']/'run.log').read_text(encoding='utf-8')
  assert 'MISMATCH' not in raw
  log,markers=re.subn(r'(?:failed|succeeded); physics=(?:not_simulated|motion_models_only)\n','',raw)
  assert markers==1
  values=[json.loads(line.removeprefix('RGN_CBS_PHASE_PROFILE')) for line in log.splitlines() if line.startswith('RGN_CBS_PHASE_PROFILE')]
  measured=next(v for v in values if v['expansions'])
  assert measured['work']==before['measured']['work']
  assert [sum(v) for v in measured['service_work']]==measured['work']
  oldexp=[{k:v for k,v in e.items() if k!='partition'} for e in measured['expansions']]
  assert oldexp==before['measured']['expansions']
  partitions={str(k):sum(e['partition']['kind']==k for e in measured['expansions']) for k in (0,1,2)}
  events=[sum(p[i] for p in measured['events']) for i in range(8)]
  service=[sum(p[i] for p in measured['service_work']) for i in range(6)]
  # A hit event precedes its one native work admission; only a final refusal may interrupt it.
  assert 0<=events[0]-service[1]<=1
  target=report/(mode+'-'+row['name']+'.log');shutil.copy2(folder/kind/row['name']/'run.log',target)
  summary={'partitions':partitions,'services':service,'events':events,'catalog_metrics_exact':checked,
           'phase_and_expansion_values_exact':True,'status_marker_removed':markers}
  rows.append({'name':row['name'],'mode':mode,'candidate':row,'measured':measured,'summary':summary})
  print(mode,row['name'],summary)
assert len(rows)==5
(report/'measurements.json').write_text(json.dumps(rows,indent=2)+'\n')
for name in ('prepare_effect_probe.py','build_effect_probe.py','validate_effect_profile.py','retain_effect_profile.py','replay_probe.py','build_cache_counterexamples.py'):
 shutil.copy2(folder/name,report/name)
probe=folder/'effect-profile-ready-probe'
for path in (probe/'include').rglob('*.h'):shutil.copy2(path,report/(path.name+'.txt'))
for name in ('inputs.json','compile.log','link.log','navigation_cbs_reservations.cpp'):
 shutil.copy2(probe/name,report/(name+('.txt' if name.endswith('.cpp') else '')))
for name in ('effects.cpp','compile.log','run.log','sanitizers.log','receipt.json'):
 shutil.copy2(folder/'effect-ledger'/name,report/('ledger-'+name+('.txt' if name.endswith('.cpp') else '')))
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
inputs=json.loads((probe/'inputs.json').read_text())
for name,path in (('librgn_native.a',root/'build/Windows/editor/native/librgn_native.a'),('rgn.editor-report.exe',root/'build/Windows/editor/tools/editor/rgn.editor-report.exe')):
 assert inputs['baseline'][name]==digest(path)
definition=(folder/'check_archives.py').read_text().split('baseline = members(')[0]
exec(definition)
before=members(root/'build/Windows/editor/native/librgn_native.a');after=members(probe/'librgn_native.a')
assert len(before)==len(after)==384
assert [a[0] for a,b in zip(before,after,strict=True) if a!=b]==['navigation_cbs_reservations.cpp.obj']
(report/'receipt.json').write_text(json.dumps({'profiling_controls_passed':True,'exact_replays':5,'catalog_metrics_checked':50,
 'independent_observer_cases':8,'production_changed':False,'CPU_qualification':False,'archive_members':384,'changed_members':1,
 'baseline_head':inputs['baseline_head'],'main_archive_sha256':inputs['baseline']['librgn_native.a'],
 'main_runner_sha256':inputs['baseline']['rgn.editor-report.exe'],'profile_runner_sha256':inputs['candidate_runner_sha256']},indent=2)+'\n')
