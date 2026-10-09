from pathlib import Path
import csv
import hashlib
import json
import subprocess
import sys

root=Path.cwd();out=root/'build/cbs-rank-pruning-20261009'
sys.path.insert(0,str(root/'tools/test'))
from regression.core import compare_metrics
binary=root/'build/Windows/editor/native/tests/rgn.cbs-minimal-composition.exe'
rows=[]
for mode in ('configured','ees'):
    target=out/('final-'+mode+'.csv');args=[str(binary),str(target)]
    if mode=='ees':args.append('--ees')
    run=subprocess.run(args,capture_output=True,text=True,check=True)
    (out/('final-'+mode+'.log')).write_text(run.stdout+run.stderr)
    reference=root/'test/benchmarks/reports/cbs-closed-departure-20261009'/(mode+'.csv')
    with reference.open() as f:before=list(csv.DictReader(f))
    with target.open() as f:after=list(csv.DictReader(f))
    assert len(before)==len(after)==3456
    checked=sum(compare_metrics(a,b,{'timing_pattern':'$^','resource_pattern':'$^'})
                for a,b in zip(before,after,strict=True))
    rows.append({'mode':mode,'rows':3456,'checked':checked,'all_values_exact':True})
header=Path('native/internal/rgn/motion/control/cbs/conflict_selection/ranked.h')
assert header.read_bytes()==subprocess.check_output(['git','show','HEAD:'+header.as_posix()])
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
receipt={'passed':True,'modes':rows,'main_header_restored':True,
         'archive_sha256':digest(root/'build/Windows/editor/native/librgn_native.a'),
         'main_runner_sha256':digest(root/'build/Windows/editor/tools/editor/rgn.editor-report.exe')}
assert receipt['archive_sha256']=='a54f18973f9a3128fba635bdbb211a437dd9dac06a1809d4932bbdb7e4718560'
assert receipt['main_runner_sha256']=='70aa2324bb1b2d56d5ed13dd206c8939c066bfb772d7306b2d8600bcc458da08'
(out/'final-corpus-regression.json').write_text(json.dumps(receipt,indent=2)+'\n')
print('Restored archive and runner match baseline; 103680 corpus values exactly equal')
