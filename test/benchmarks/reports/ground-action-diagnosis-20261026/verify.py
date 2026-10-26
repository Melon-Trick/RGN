from pathlib import Path
import hashlib,json,zipfile
r=Path(__file__).resolve().parent
q=json.loads((r/'diagnosis.json').read_text(encoding='utf-8'))
with zipfile.ZipFile(r/'evidence.zip') as z:
 records=json.loads(z.read('members.json'))
 assert set(z.namelist())==set(records)|{'members.json'}
 for name,row in records.items():
  data=z.read(name);assert len(data)==row['bytes'] and hashlib.sha256(data).hexdigest()==row['sha256'],name
 b=json.loads(z.read('journeys-baseline/result.json'))
 js=[j for case in b['rows'] for j in case['journeys']]
 assert len(js)==q['journeys']==43
 assert sum(j['state']==5 for j in js)==q['arrivals']==35
 assert sum(j['original_actions'] for j in js)==q['selected_actions']==54
 assert sum(j['executions'] for j in js)==sum(j['acknowledged'] for j in js)==46
 assert all(j['original_actions']==j['planned_actions'] for j in js)
 assert [j for j in js if j['state']!=5]==q['failed']
 assert len(json.loads(z.read('edge-fans.json')))==q['unique_edge_fans']==3
assert json.loads((r/'cleanup.json').read_text(encoding='utf-8'))['confirmed_removed']
print('Verified diagnostic:35/43 arrivals,46 acknowledgements,8 preserved refusals; no closure.')
