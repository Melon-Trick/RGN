"""Verify retained negative observations, source scope and native provenance."""
from pathlib import Path
import argparse,hashlib,json,zipfile
p=argparse.ArgumentParser();p.add_argument('--current',action='store_true');args=p.parse_args()
base=Path(__file__).resolve().parent;root=base.parents[3];manifest=json.loads((base/'manifest.json').read_text())
def sha(data):return hashlib.sha256(data).hexdigest()
archive=base/manifest['archive']['file'];assert sha(archive.read_bytes())==manifest['archive']['sha256']
with zipfile.ZipFile(archive) as z:
    assert set(z.namelist())==set(manifest['entries'])
    for name,row in manifest['entries'].items():
        data=z.read(name);assert len(data)==row['bytes'] and sha(data)==row['sha256'],name
    for path,row in manifest['sources'].items():
        assert sha(z.read('source/'+path))==row['sha256'],path
        if args.current:assert sha((root/path).read_bytes().replace(b'\r\n',b'\n'))==row['sha256_lf'],path
    comparison=json.loads(z.read('evidence/comparison.json'))
    assert comparison['passed'] and not comparison['candidate_progress_passed']
    assert len(comparison['rows'])==3 and all(not r['progress']['passed'] for r in comparison['rows'])
    conclusion=json.loads(z.read('evidence/conclusion.json'));assert conclusion['passed']
    minimal=conclusion['minimal_waypoint_variants'];assert len(minimal)==12 and all(r['direct_status']==0 and r['retained_status']==2 for r in minimal)
    for name in ['forward','reverse','shuffle-19']:
        assert (base/(name+'-progress.png')).read_bytes()==z.read('evidence/'+name+'-progress.png')
print('verified',len(manifest['entries']),'artifacts;',len(manifest['sources']),'sources; negative progress retained; remaining108/212,104open')
