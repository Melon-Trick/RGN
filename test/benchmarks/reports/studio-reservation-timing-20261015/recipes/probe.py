from pathlib import Path
import copy,hashlib,json,shutil,sys,tempfile
OUT=Path(__file__).resolve().parent;ROOT=OUT.parents[1];OLD=ROOT/'build/ground-arrival-approach-20261015';sys.path.insert(0,str(ROOT/'tools/editor/tests'))
from arrival_subregions import fixture
from crowd_matrix import run
identity=json.loads((OUT/'identity.json').read_text());LIVE=Path(tempfile.mkdtemp(prefix='rgn-arrival-coverage-probe-'));rows=[];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def execute(role,runner,name,count,delay=None):
 scene=fixture(name,count)
 if delay is not None:scene['reservations']['maximum_delay_steps']=delay
 key=f'{count}-{name}';folder=LIVE/role;folder.mkdir(exist_ok=True);row=run(runner,folder,key,source_scene=scene,original_regions=scene);data=json.loads((folder/key/'report.json').read_text());row.update(role=role,catalog=data['reservations']['catalog_result']);assert row['safety_passed'],row;rows.append(row);(LIVE/'summary.json').write_text(json.dumps(rows,indent=2)+'\n');print(role,key,row['arrived'],row['passed'],row['catalog']['status'],flush=True)
try:
 for role,trial in identity['trials'].items():
  runner=Path(trial['path']);assert sha(runner)==trial['sha256']
  for count in (4,8,16):
   for name in ('doorway64','island64','counterflow64'):execute(role,runner,name,count)
 reference=Path(identity['reference']['path']);assert sha(reference)==identity['reference']['sha256']
 for delay in (200,400):
  for name,count in (('island64',8),('island64',16),('counterflow64',16)):execute('horizon-'+str(delay),reference,name,count,delay)
finally:
 (LIVE/'summary.json').write_text(json.dumps(rows,indent=2)+'\n');shutil.copytree(LIVE,OUT/'probe',dirs_exist_ok=True)
