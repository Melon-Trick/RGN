from pathlib import Path
import json,sys,tempfile
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'tools/editor/tests'))
from arrival_subregions import fixture
from crowd_matrix import run
out=Path(tempfile.mkdtemp(prefix="timing-matrix-",dir=Path(__file__).resolve().parent));rows=[]
exe=ROOT/'build/Windows/editor/tools/editor/rgn.editor-report.exe'
for mode in ('legacy','explicit'):
 for count in (4,8,16):
  for name in ('doorway64','island64','counterflow64'):
   for transform in ('identity','quarter-turn'):
    for order in ('forward','reverse','shuffle-19'):
     scene=fixture(name,count)
     if mode=='explicit':scene['editor_schema']=4;scene['reservations']['delay_step_seconds']=.05
     key=f'{mode}-{count}-{name}-{transform}-{order}';row=run(exe,out,key,order,transform,source_scene=scene,original_regions=scene)
     data=json.loads((out/key/'report.json').read_text(encoding='utf-8'));row.update(mode=mode,delay_step_seconds=data['reservations']['delay_step_seconds'],maximum_delay_seconds=data['reservations']['configured_maximum_delay_seconds'],catalog=data['reservations']['catalog_result']);rows.append(row)
     (out/'summary.json').write_text(json.dumps(rows,indent=2),encoding='utf-8');print(key,row.get('arrived'),row['passed'],row['catalog']['status'],flush=True)
