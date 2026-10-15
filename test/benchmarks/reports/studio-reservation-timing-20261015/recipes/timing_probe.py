from pathlib import Path
import json,sys,tempfile
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'tools/editor/tests'))
from arrival_subregions import fixture
from crowd_matrix import run
out=Path(tempfile.mkdtemp(prefix="timing-probe-",dir=Path(__file__).resolve().parent));rows=[]
exe=ROOT/'build/Windows/editor/tools/editor/rgn.editor-report.exe'
for cadence in (.05,.1):
 for count in (8,16):
  for name in ('doorway64','island64','counterflow64'):
   scene=fixture(name,count);scene['editor_schema']=4;scene['reservations']['delay_step_seconds']=cadence
   key=f'{cadence}-{count}-{name}';row=run(exe,out,key,source_scene=scene,original_regions=scene)
   data=json.loads((out/key/'report.json').read_text(encoding='utf-8'));row.update(configuration={k:v for k,v in data['reservations'].items() if k != 'catalog_result'},catalog=data['reservations']['catalog_result']);rows.append(row)
   (out/'summary.json').write_text(json.dumps(rows,indent=2),encoding='utf-8');print(key,row.get('arrived'),row['passed'],row['catalog']['status'],flush=True)
