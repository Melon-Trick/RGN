import argparse
import hashlib
import json
import sys
from types import SimpleNamespace
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
OUT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT/'tools/editor/tests'))
from formation_routing import execute
parser=argparse.ArgumentParser()
parser.add_argument('--names',nargs='+',default=['catalog-24-volume-True'])
parser.add_argument('--destination',default='first')
args=parser.parse_args()
destination=OUT/args.destination;destination.mkdir(exist_ok=True)
def stable(value):
    if isinstance(value,dict): return {key:stable(v) for key,v in value.items() if not key.endswith(('_ms','_ns'))}
    if isinstance(value,list): return [stable(v) for v in value]
    return value
phases=['other','base_bound','propagated_bound']
services=['residual','pair_read','route_minimum','scalar_solve','refinement']
events=['scalar_reads','scalar_hits','scalar_partial_hits','mask_reads','mask_hits','mask_partial_hits',
 'primed_scalar_hits','scalar_reuses','scalar_attempts','scalar_completed','scalar_partial',
 'mask_reuses','mask_attempts','mask_completed','mask_partial','scalar_evictions','mask_evictions',
 'bound_calls','refinement_calls','refinement_collected','refinement_improved']
rows=[]
for name in args.names:
    source=ROOT/'build/cbs-ees-20261009/history-inputs/runs'/name/'scene.json'
    for mode in ('exact','bounded_arrival'):
        scene=json.loads(source.read_text(encoding='utf-8'))
        scene['reservations']['cbs'].update(search_algorithm=mode,maximum_objective_factor=1. if mode=='exact' else 1.25)
        reports={}
        for role,exe in (('reference',ROOT/'build/Windows/editor/tools/editor/rgn.editor-report.exe'),('observer',OUT/'rgn.editor-report.exe')):
            folder=destination/(name+'-'+mode)/role
            if (folder/'exit.json').exists():
                assert json.loads((folder/'scene.json').read_text(encoding='utf-8'))==scene
                saved=json.loads((folder/'exit.json').read_text(encoding='utf-8'))
                assert saved['binary_sha256']==hashlib.sha256(exe.read_bytes()).hexdigest()
                process=SimpleNamespace(returncode=saved['exit_code'])
                data=json.loads((folder/'report.json').read_text(encoding='utf-8'))
            else:
                process,data=execute(exe,folder,scene)
                (folder/'exit.json').write_text(json.dumps({'exit_code':process.returncode,'binary_sha256':hashlib.sha256(exe.read_bytes()).hexdigest()}),encoding='utf-8')
            assert process.returncode in (0,3) or (process.returncode==1 and data['navigation']=='failed' and data['reservations']['catalog_result']['status']==4),(name,mode,role,process.returncode)
            reports[role]=data
            print(name,mode,role,data['navigation'],data['reservations']['catalog_result']['expansions'],flush=True)
        assert stable(reports['reference'])==stable(reports['observer']),(name,mode)
        log=(destination/(name+'-'+mode)/'observer/run.log').read_text(encoding='utf-8')
        assert 'RGN_CBS_MINIMUM_MISMATCH' not in log
        observations=[json.loads(line.removeprefix('RGN_CBS_MINIMUM_PROFILE')) for line in log.splitlines() if line.startswith('RGN_CBS_MINIMUM_PROFILE')]
        assert observations,(name,mode)
        work=sum(sum(sum(row) for row in item['work']) for item in observations)
        assert work==reports['observer']['reservations']['catalog_result']['expansions'],(name,mode,work)
        row={'name':name,'mode':mode,'source_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),
          'configuration':scene['reservations']['cbs'],'functional_equal':True,'observations':observations,
          'catalog':reports['observer']['reservations']['catalog_result'],
          'arrivals':sum(a['arrival_s'] is not None for a in reports['observer']['agents']),
          'work_by_phase':{p:{s:sum(item['work'][pi][si] for item in observations) for si,s in enumerate(services)} for pi,p in enumerate(phases)},
          'events_by_phase':{p:{e:sum(item['events'][pi][ei] for item in observations) for ei,e in enumerate(events)} for pi,p in enumerate(phases)}}
        rows.append(row)
        (destination/'measurements.json').write_text(json.dumps(rows,indent=2),encoding='utf-8',newline='\n')
        print('Exclusive work',row['work_by_phase'],flush=True)
(destination/'receipt.json').write_text(json.dumps({'passed':True,'cases':len(rows),'scope':'private current exact/bounded observer; equality and accepted-work reconciliation, not progress or CPU qualification'},indent=2),encoding='utf-8',newline='\n')
