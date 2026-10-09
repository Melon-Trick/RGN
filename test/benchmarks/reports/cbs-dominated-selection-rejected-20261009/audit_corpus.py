from pathlib import Path
import csv
import json
import subprocess
import sys

root=Path.cwd();out=root/'build/cbs-rank-pruning-20261009'
binary=root/'build/Windows/editor/native/tests/rgn.cbs-minimal-composition.exe'
sys.path.insert(0,str(root/'tools/test'))
from regression.core import compare_metrics

result=[]
for mode in ('configured','ees'):
    target=out/(mode+'.csv')
    if mode=='ees':
        run=subprocess.run([str(binary),str(target),'--ees'],capture_output=True,text=True,check=True)
        (out/'ees-corpus.log').write_text(run.stdout+run.stderr)
    reference=root/'test/benchmarks/reports/cbs-closed-departure-20261009'/(mode+'.csv')
    with reference.open() as stream:before=list(csv.DictReader(stream))
    with target.open() as stream:after=list(csv.DictReader(stream))
    assert len(before)==len(after)==3456
    failures=[];checked=0;up=0;down=0
    for index,(expected,actual) in enumerate(zip(before,after,strict=True)):
        nonwork_before={k:v for k,v in expected.items() if not k.endswith('_work')}
        nonwork_after={k:v for k,v in actual.items() if not k.endswith('_work')}
        compare_metrics(nonwork_before,nonwork_after,{'timing_pattern':'$^','resource_pattern':'$^'})
        if mode=='ees':compare_metrics(expected,actual,{'timing_pattern':'$^','resource_pattern':'$^'})
        checked+=len(expected)
        for key in ('minimal_work','optimized_work'):
            delta=int(actual[key])-int(expected[key]);up+=delta>0;down+=delta<0
            if delta>0:failures.append({'row':index,'trial':expected['trial'],'routes':expected['routes'],
                                      'variant':expected['variant'],'factor':expected['factor'],
                                      'metric':key,'before':expected[key],'after':actual[key]})
    result.append({'mode':mode,'rows':3456,'checked':checked,'all_non_work_values_exact':True,
                   'increased_work_values':up,'decreased_work_values':down,'resource_failures':failures,
                   'before_optimized_work':sum(int(r['optimized_work']) for r in before),
                   'after_optimized_work':sum(int(r['optimized_work']) for r in after)})
assert result[0]['resource_failures'] and not result[1]['resource_failures']
(out/'rejected-corpus-regression.json').write_text(json.dumps({'passed':False,'rejected':True,'modes':result},indent=2)+'\n')
for r in result:print(r['mode'],'increases',r['increased_work_values'],'decreases',r['decreased_work_values'],
                     'before',r['before_optimized_work'],'after',r['after_optimized_work'])
