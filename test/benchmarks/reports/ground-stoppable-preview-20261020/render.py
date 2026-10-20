"""Render the offline preparation witness from retained native outputs."""
from pathlib import Path
import importlib.util,json,tarfile
folder=Path(__file__).resolve().parent
manifest=json.loads((folder/'qualification.json').read_text())
witness=json.loads((folder/'preparation-witness.json').read_text())
rows=[r for r in witness['rows'] if r['selected_mode']=='braking_prefix']
wanted=set()
for row in rows:
 name=row['case'];wanted.update(['reference/'+name+'.json','finite-braking-prefix/finite-braking-prefix/'+name+'.json','inputs/'+name+'/capture.json','inputs/'+name+'/scene.json'])
selected={}
with tarfile.open(folder/manifest['archive']['file'],'r|*') as archive:
 for member in archive:
  if member.name in wanted:selected[member.name]=json.load(archive.extractfile(member))
assert selected.keys()==wanted
figure={'title':'Contrôles natifs isolés · sélecteur non intégré','candidate_label':'Freinage · témoin hors ligne','cases':[]}
for row in rows:
 name=row['case'];actor=row['actor'];capture=selected['inputs/'+name+'/capture.json']
 before=next(r for r in selected['reference/'+name+'.json']['results'] if r['actor']==actor)
 after=next(r for r in selected['finite-braking-prefix/finite-braking-prefix/'+name+'.json']['results'] if r['actor']==actor)
 fixed=[{k:a[k] for k in ['position','center_offset','radius']} for a in capture['actors'] if a['enabled'] and(a['parked'] or a['arrived'])]
 figure['cases'].append({'label':'Acteur '+str(actor),'prediction_steps':row['configured_prediction_steps'],'before':before,'after':after,'fixed':fixed})
import tempfile
with tempfile.TemporaryDirectory(prefix='rgn-stopping-figure-') as temporary:
 source=Path(temporary)/'figure.json';source.write_text(json.dumps(figure))
 spec=importlib.util.spec_from_file_location('native_figure',folder.parents[3]/'tools/visualization/render_braking_preview.py');renderer=importlib.util.module_from_spec(spec);spec.loader.exec_module(renderer)
 renderer.render(source,folder/'preparation-witness.png')
print('Native witness cases rendered:',len(figure['cases']))
