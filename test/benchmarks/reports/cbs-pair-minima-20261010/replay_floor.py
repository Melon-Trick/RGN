import argparse
import hashlib
import json
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT/'tools/editor/tests'))
from formation_routing import execute
from crowd_audit import audit
parser=argparse.ArgumentParser()
parser.add_argument('--names',nargs='+',default=['catalog-24-volume-True'])
args=parser.parse_args()
DEST=OUT/'stronger-floor/maps';DEST.mkdir(exist_ok=True)
rows=[]
for name in args.names:
 source=ROOT/'build/cbs-ees-20261009/history-inputs/runs'/name/'scene.json'
 for mode in ('exact','bounded_arrival'):
  scene=json.loads(source.read_text(encoding='utf-8'));scene['reservations']['cbs'].update(search_algorithm=mode,maximum_objective_factor=1. if mode=='exact' else 1.25)
  reference_folder=OUT/('first' if name=='catalog-24-volume-True' else 'variants')/(name+'-'+mode)/'reference'
  before=json.loads((reference_folder/'report.json').read_text(encoding='utf-8'))
  folder=DEST/(name+'-'+mode)
  process,data=execute(OUT/'stronger-floor/rgn.editor-report.exe',folder,scene)
  assert json.loads((reference_folder/'scene.json').read_text(encoding='utf-8'))==scene
  row={'name':name,'mode':mode,'before':before['reservations']['catalog_result'],'after':data['reservations']['catalog_result'],
       'arrivals':sum(a['arrival_s'] is not None for a in data['agents']),'exit_code':process.returncode,
       'configuration_equal':data['reservations']['cbs']==scene['reservations']['cbs'],'safety':audit(data,scene)}
  assert row['configuration_equal']
  assert row['after']['expansions']<=scene['reservations']['cbs']['maximum_expansions']
  assert row['after']['search_bytes']<=scene['reservations']['cbs']['maximum_bytes']
  logs=(folder/'run.log').read_text(encoding='utf-8');assert 'RGN_CBS_MINIMUM_MISMATCH' not in logs
  row['profiles']=[json.loads(line.removeprefix('RGN_CBS_MINIMUM_PROFILE')) for line in logs.splitlines() if line.startswith('RGN_CBS_MINIMUM_PROFILE')]
  row['increases']={k:[row['before'][k],row['after'][k]] for k in ('expansions','admitted_nodes','search_bytes','preparation_bytes') if row['after'][k]>row['before'][k]}
  rows.append(row);(DEST/'measurements.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
  print(name,mode,'arrivals',row['arrivals'],'work',row['after']['expansions'],'increases',row['increases'],flush=True)
