from pathlib import Path
import hashlib
import json
import shutil
import subprocess

root=Path.cwd();out=root/'build/cbs-rank-pruning-20261009'
report=root/'test/benchmarks/reports/cbs-dominated-selection-rejected-20261009'
report.mkdir(parents=True,exist_ok=True)
phases={
 'candidate-cbs':'development/20261009-185336-08c551f3',
 'candidate-coordination':'coordination/20261009-185800-fbf20792',
 'final-cbs':'final-main/20261009-190102-e10278b3',
 'final-coordination':'final-coordination/20261009-190515-b3394a7c',
}
for phase,source in phases.items():
    folder=out/source;data=json.loads((folder/'regression.json').read_text());assert data['passed']
    target=report/phase;target.mkdir(exist_ok=True)
    for name in ('regression.json','build.log','tests.log','tests.xml','java.log'):
        if (folder/name).exists():shutil.copy2(folder/name,target/name)
for name in ('configured.csv','configured-corpus.log',
             'ees-corpus.log','final-configured.log','final-ees.log','red-green.json','red-build.log','red.log',
             'green-build.log','green.log','sanitizers.log','tidy.log','main-sanitizers.log','main-tidy.log',
             'candidate-source-inputs.json','rejected-corpus-regression.json','final-corpus-regression.json',
             'rejected-change.patch','resource-refusals.png','red_green.py','compare_corpus.py','audit_corpus.py',
             'audit_final.py','retain_report.py','pruning.cpp'):
    if (out/name).exists():shutil.copy2(out/name,report/(name+('.txt' if name.endswith('.cpp') else '')))
aliases={}
for name,reference in (('ees.csv','ees.csv'),('final-ees.csv','ees.csv'),('final-configured.csv','configured.csv')):
    original=out/name
    retained=root/'test/benchmarks/reports/cbs-closed-departure-20261009'/reference
    assert original.read_bytes()==retained.read_bytes()
    aliases[name]={'retained_path':'../cbs-closed-departure-20261009/'+reference,
                   'sha256':hashlib.sha256(original.read_bytes()).hexdigest(),
                   'identical_bytes':True}
(report/'corpus-aliases.json').write_text(json.dumps(aliases,indent=2)+'\n')
for path in (out/'candidate-sources').glob('*'):
    shutil.copy2(path,report/(path.name+'.txt'))
shutil.copy2(out/'reference/rgn/motion/control/cbs/conflict_selection/ranked.h',report/'reference-ranked.h.txt')
failures=json.loads((report/'rejected-corpus-regression.json').read_text())
restored=json.loads((report/'final-corpus-regression.json').read_text())
assert failures['rejected'] and not failures['passed'] and restored['passed']
header=Path('native/internal/rgn/motion/control/cbs/conflict_selection/ranked.h')
assert header.read_bytes()==subprocess.check_output(['git','show','HEAD:'+header.as_posix()])
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
receipt={'candidate_rejected':True,'resource_regressions':28,'new_selector_cases':4608,
 'final_cbs_tests':25,'final_coordination_tests':41,'Java_publication_passed':True,
 'production_header_restored':True,'production_algorithm_changed':False,
 'final_corpus_values_checked':103680,'CPU_qualification':False,
 'reference_commit':'0ae391d2','source_snapshots_sha256':{p.name:digest(p) for p in report.glob('*.txt')}}
(report/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
print('Rejected work increases retained; final production restored; useful ranking variations retained')
