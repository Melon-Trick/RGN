from pathlib import Path
import hashlib,json,subprocess,sys
root=Path.cwd();out=root/'build/cbs-ees-minimal-ablation-20261009/current-reference';out.mkdir(exist_ok=True);old=root/'build/cbs-ees-20261009/history-inputs';binary=root/'build/Windows/editor/tools/editor/rgn.editor-report.exe';digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest();frozen=digest(binary);sys.path.insert(0,str(root/'tools/editor/tests'));from formation_routing import replay
rows=[]
for original in json.loads((old/'summary.json').read_text()):
 name=original['name'];
 if name not in ('catalog-12-volume-False','catalog-12-volume-True','catalog-24-volume-False'):continue
 source=old/'runs'/name/'scene.json';scene=json.loads(source.read_text());scene['reservations']['cbs'].update(search_algorithm='estimated_arrival',maximum_objective_factor=1.25);folder=out/name;row={'name':name,'source_sha256':digest(source),'actors':len(scene['actors']),'caps':scene['reservations']['cbs'],'passed':False}
 try:
  row.update(replay(binary,folder,name,scene));report=json.loads((folder/'report.json').read_text());assert report['reservations']['cbs']==row['caps'];m=row['catalog'];assert m['expansions']<=row['caps']['maximum_expansions'] and m['admitted_nodes']<=row['caps']['maximum_nodes'] and m['search_bytes']<=row['caps']['maximum_bytes'];row['passed']=True
 except (AssertionError,subprocess.TimeoutExpired,OSError,ValueError,KeyError) as error:
  if (folder/'summary.json').exists():row.update(json.loads((folder/'summary.json').read_text()))
  row['error']=str(error)
 rows.append(row);(out/'summary.json').write_text(json.dumps(rows,indent=2)+'\n');print(name,'passed',row['passed'],'arrived',row.get('arrived'),'work',row.get('catalog',{}).get('expansions'),flush=True)
assert digest(binary)==frozen
(out/'receipt.json').write_text(json.dumps({'binary_sha256':frozen,'cases':len(rows),'all_passed':all(r['passed'] for r in rows),'CPU_qualification':False},indent=2)+'\n')
raise SystemExit(0 if all(r['passed'] for r in rows) else 1)
