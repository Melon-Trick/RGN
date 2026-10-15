from pathlib import Path
import hashlib,json,shlex,shutil,subprocess,tempfile
OUT=Path(__file__).resolve().parent;ROOT=OUT.parents[1];OLD=ROOT/'build/ground-arrival-approach-20261015';BASE=Path('/home/riege/rgn-cbs-adaptive-budget-20261012/candidate');BUILD=BASE/'build';DEST=Path('/home/riege/rgn-ground-arrival-coverage-20261015');DEST.mkdir(exist_ok=True)
LIVE=Path(tempfile.mkdtemp(prefix='rgn-arrival-coverage-build-'));rows=[];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest();reference=json.loads((OLD/'identity.json').read_text());assert sha(Path(reference['candidate_archive']))==reference['candidate_archive_sha256'];assert sha(Path(reference['path']))==reference['sha256']
commands=subprocess.check_output(['ninja','-C',str(BUILD),'-t','commands','rgn.editor-report'],text=True).splitlines()
template=shlex.split(next(c for c in commands if c.endswith(' -c '+str(BASE/'source/native/src/engine/session/navigation_reservation_route_candidates.cpp'))));link=shlex.split(next(c for c in commands if ' -o tools/editor/rgn.editor-report ' in c))[2:-2]
archives={'native/librgn_native.a':reference['candidate_archive'],'tools/editor/librgn_editor_simulation.a':reference['editor_archive']};archives.update({k:v['path'] for k,v in reference['additional_editor_archives'].items()});record={'reference':reference,'base_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),'trials':{}}
previous=json.loads((OUT/'identity.json').read_text());record['trials'].update(previous['trials'])
def run(args,label):
 p=subprocess.run(args,cwd=BUILD,capture_output=True,timeout=240);(LIVE/(label+'.log')).write_bytes(p.stdout+p.stderr);rows.append({'label':label,'command':args,'exit':p.returncode});assert p.returncode==0,(label,p.stderr.decode(errors='replace')[-1800:])
try:
 for name in ('flow','flow-circle','flow-front'):
  folder=DEST/name;folder.mkdir(exist_ok=True);obj=folder/'navigation_reservation_arrival_candidates.cpp.o';source=OUT/'sources'/(name+'.cpp');args=[a.replace(str(BASE/'source/native'),str(ROOT/'native')) for a in template];args[args.index('-c')+1]=str(source);args[args.index('-o')+1]=str(obj);args[args.index('-MF')+1]=str(obj)+'.d';run(args,'compile-'+name)
  archive=folder/'candidate.a';shutil.copy2(reference['candidate_archive'],archive);run(['ar','r',str(archive),str(obj)],'archive-'+name)
  runner=folder/'candidate-report';args=[str(archive) if a=='native/librgn_native.a' else archives.get(a,a) for a in link];args[args.index('-o')+1]=str(runner);run(args,'link-'+name)
  record['trials'][name]={'path':str(runner),'sha256':sha(runner),'source':str(source.relative_to(ROOT)),'source_sha256':sha(source),'object':str(obj),'object_sha256':sha(obj),'archive':str(archive),'archive_sha256':sha(archive)};(OUT/'identity.json').write_text(json.dumps(record,indent=2)+'\n');print(name,'linked',flush=True)
finally:
 (LIVE/'commands.json').write_text(json.dumps(rows,indent=2)+'\n');shutil.copytree(LIVE,OUT/'build-receipts-flow',dirs_exist_ok=True)
