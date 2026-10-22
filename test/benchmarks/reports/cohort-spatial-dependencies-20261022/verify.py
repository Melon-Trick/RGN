"""Verify retained artifacts and optionally the qualified current source scope."""
from pathlib import Path
import argparse,hashlib,json,zipfile
p=argparse.ArgumentParser();p.add_argument('--current',action='store_true');args=p.parse_args()
base=Path(__file__).resolve().parent;root=base.parents[3]
manifest=json.loads((base/'manifest.json').read_text())
def sha(data):return hashlib.sha256(data).hexdigest()
archive=base/manifest['archive']['file'];assert sha(archive.read_bytes())==manifest['archive']['sha256']
with zipfile.ZipFile(archive) as z:
    assert set(z.namelist())==set(manifest['entries'])
    for name,row in manifest['entries'].items():
        data=z.read(name);assert len(data)==row['bytes'] and sha(data)==row['sha256'],name
    for path,row in manifest['sources'].items():
        assert sha(z.read('source/'+path))==row['sha256'],path
        if args.current:assert sha((root/path).read_bytes().replace(b'\r\n',b'\n'))==row['sha256_lf'],path
    assert (base/'initial-conflicts.png').read_bytes()==z.read('evidence/initial-conflicts.png')
    for name in ['witness-checks.json','visual-checks.json','archive-stability.json']:
        assert json.loads(z.read('evidence/'+name))['passed'],name
print('verified',len(manifest['entries']),'artifacts;',len(manifest['sources']),'sources; remaining108/212,104open')
