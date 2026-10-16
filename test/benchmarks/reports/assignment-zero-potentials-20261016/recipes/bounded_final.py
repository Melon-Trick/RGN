import copy
import hashlib
import json
from pathlib import Path
import shutil
import sys
import tempfile
OUT=Path(__file__).resolve().parent
ROOT=OUT.parents[1]
sys.path.insert(0,str(ROOT/'tools/editor/tests'))
from formation_routing import replay
LIVE=Path(tempfile.mkdtemp(prefix='rgn-cbs-realistic-goal-'))
identity=json.loads((OUT/'candidate.json').read_text())
runner=Path(identity['path'])
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(runner)==identity['sha256']
inputs=sorted((ROOT/'build/cbs-entry-slope-20261011/maps').glob('catalog-24-*-bounded_arrival/scene.json'))
assert len(inputs)==8
rows=[]
for source in inputs:
    scene=json.loads(source.read_text(encoding='utf-8'))
    assert len(scene['actors'])==24
    scene['reservations']['cbs'].update(budget_mode='time_and_memory',maximum_seconds=1.,
        maximum_expansions=0,maximum_nodes=0)
    caps=copy.deepcopy(scene['reservations']['cbs'])
    assert caps['maximum_bytes']==67108864 and caps['maximum_objective_factor']==1.25
    target=LIVE/source.parent.name
    try:
        result=replay(runner,target,source.parent.name,scene)
        report=json.loads((target/'report.json').read_text())
        assert report['reservations']['cbs']==caps
        assert result['catalog']['status']==0 and result['catalog']['search_bytes']<=caps['maximum_bytes']
        row={'case':source.parent.name,'input_sha256':sha(source),'runner_sha256':sha(runner),
             'policy':caps,'result':result,'passed':True}
    except Exception as e:
        row={'case':source.parent.name,'input_sha256':sha(source),'runner_sha256':sha(runner),
             'policy':caps,'passed':False,'error':repr(e)}
    finally:
        if target.exists():shutil.copytree(target,OUT/'bounded-campaign'/source.parent.name,dirs_exist_ok=True)
    rows.append(row)
    (OUT/'bounded-results.json').write_text(json.dumps(rows,indent=2)+'\n',encoding='utf-8')
    print(source.parent.name,'pass' if row['passed'] else row['error'],flush=True)
assert all(r['passed'] for r in rows), 'retain every failure; milestone not complete'
