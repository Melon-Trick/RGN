import hashlib
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent

def read(path): return json.loads(path.read_text(encoding='utf-8'))
def canonical(value): return json.dumps(value,sort_keys=True,separators=(',',':'),ensure_ascii=False).encode('utf-8')
def stable(value):
    if isinstance(value,dict): return {k:stable(v) for k,v in value.items() if not k.endswith(('_ms','_ns'))}
    if isinstance(value,list): return [stable(v) for v in value]
    return value

cutoff=(OUT/'profile.py').stat().st_mtime
baselines={}
paths=list((ROOT/'build/Windows/editor/tools/editor').glob('cbs-*/*/*/report.json'))
paths+=list((ROOT/'build/cbs-generalization-20261009/maps').glob('*/report.json'))
paths+=list((ROOT/'build/cbs-generalization-20261009/historical-shaft-return').glob('run-*/*/report.json'))
for path in sorted(paths,key=lambda p:p.stat().st_mtime):
    if path.stat().st_mtime < cutoff:
        data=read(path);baselines[hashlib.sha256(canonical(data['scene'])).hexdigest()]=(path,data)

rows=[]
for prefix in ('cbs-bounded-maps-','cbs-generalization-'):
    for group in (ROOT/'build/Windows/editor/tools/editor').glob(prefix+'*'):
        receipt=max(group.glob('run-*/summary.json'),key=lambda p:p.stat().st_mtime)
        if receipt.stat().st_mtime < cutoff: raise ValueError(f'Missing current replay: {group}')
        for summary in read(receipt):
            assert summary['passed'],summary
            if group.name.endswith('refusals'): continue
            path=receipt.parent/summary['name']/'report.json'; data=read(path)
            key=hashlib.sha256(canonical(data['scene'])).hexdigest()
            baseline,before=baselines[key]
            assert stable(data)==stable(before),path
            assert summary['catalog']==before['reservations']['catalog_result']
            rows.append({'name':summary['name'],'group':group.name,'scene_sha256':key,
                'baseline':str(baseline.relative_to(ROOT)),'candidate':str(path.relative_to(ROOT)),
                'functional_sha256':hashlib.sha256(canonical(stable(data))).hexdigest(),
                'all_functional_fields_equal':True,'catalog':summary['catalog'],
                'baseline_build_ms':before['build_ms'],'candidate_build_ms':data['build_ms'],
                'arrived':summary['arrived'],'safety_passed':summary['safety_passed']})
assert len(rows)==36,len(rows)
result={'passed':True,'replays':len(rows),'arrivals':sum(r['arrived'] for r in rows),
        'exact_catalog_fields':sum(len(r['catalog']) for r in rows),
        'normalization':'Only keys ending _ms or _ns removed recursively. Everything else compared exactly.',
        'rows':rows}
(OUT/'map-comparison.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
print({k:v for k,v in result.items() if k!='rows'})
