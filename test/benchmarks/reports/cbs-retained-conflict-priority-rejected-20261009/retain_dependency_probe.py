from pathlib import Path
import hashlib
import json
import shutil

root=Path.cwd(); out=root/'build/cbs-refinement-ablation-20261009'
report=root/'test/benchmarks/reports/cbs-retained-conflict-priority-rejected-20261009'
report.mkdir(parents=True,exist_ok=True)
folder=out/'dependency-ees'
baseline=json.loads((root/'test/benchmarks/reports/cbs-closed-departure-20261009/ees-large/summary.json').read_text())
rows=json.loads((folder/'summary.json').read_text())
assert len(rows)==4
comparisons=[]
for row in rows:
    before=next(b for b in baseline if b['name']==row['name'])
    assert row['source_sha256']==before['source_sha256'] and row['caps']==before['caps']
    assert row['safety_passed'] and row['catalog']['status']==4
    assert row['catalog']['expansions']==row['caps']['maximum_expansions']
    assert row['catalog']['admitted_nodes']<=row['caps']['maximum_nodes']
    assert row['catalog']['search_bytes']<=row['caps']['maximum_bytes']
    assert row['catalog']['selected_routes']==[] and row['arrived']==0
    comparisons.append({'name':row['name'],'before_passed':before['passed'],'candidate_passed':row['passed'],
                        'before_catalog':before['catalog'],'candidate_catalog':row['catalog']})
    shutil.copy2(folder/row['name']/'run.log',report/(row['name']+'.log'))
assert sum(r['before_passed'] for r in comparisons)==1 and not any(r['candidate_passed'] for r in comparisons)
for name in ('summary.json','receipt.json'):shutil.copy2(folder/name,report/('campaign-'+name))
for name in ('compile.log','link.log','inputs.json'):shutil.copy2(out/'dependency-rank-probe'/name,report/name)
for path in (out/'dependency-rank-probe/include').rglob('*.h'):shutil.copy2(path,report/(path.name+'.txt'))
for name in ('prepare_dependency_probe.py','build_dependency_probe.py','replay_probe.py','retain_dependency_probe.py',
             'check_phase_archives.py','check_archives.py','phase-archive-isolation.json'):
    shutil.copy2(out/name,report/name)
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
inputs=json.loads((report/'inputs.json').read_text())
assert inputs['baseline']['rgn.editor-report.exe']==digest(root/'build/Windows/editor/tools/editor/rgn.editor-report.exe')
assert inputs['baseline']['librgn_native.a']==digest(root/'build/Windows/editor/native/librgn_native.a')
(report/'comparison.json').write_text(json.dumps(comparisons,indent=2)+'\n')
(report/'receipt.json').write_text(json.dumps({'rejected':True,'arrival_regressions':1,'cases':4,
    'safe_refusals':4,'production_changed':False,'CPU_qualification':False},indent=2)+'\n')
for r in comparisons:print(r['name'],'admissions',r['before_catalog']['admitted_nodes'],'->',r['candidate_catalog']['admitted_nodes'])
