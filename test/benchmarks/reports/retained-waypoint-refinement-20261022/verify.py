"""Verify the native waypoint qualification, retained artifacts and optional current scope."""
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
    d=json.loads(z.read('evidence/conclusion.json'));assert d['passed'] and d['before_regression_expected_failure']
    assert d['tests']=={'windows':25,'linux':36,'studio_windows':7,'transforms':96,'corridor_variants':12,'builtin_variants':12}
    assert d['protected_clients']==21 and d['identical_clients']==18 and d['paired_ground_clients']==3 and d['historical_pairs']==9
    assert all(r['catalog']['status']==4 and r['published_frames']==0 for r in d['actual_catalogs'])
    assert (base/'waypoint-paths.png').read_bytes()==z.read('evidence/waypoint-paths.png')
assert 'BENCHMARK_PENDING' not in (base/'README.md').read_text()
print('verified',len(manifest['entries']),'artifacts;',len(manifest['sources']),'sources; remaining108/212,104open')
