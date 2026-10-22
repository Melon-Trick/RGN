from pathlib import Path
import argparse, hashlib, json, zipfile
p=argparse.ArgumentParser();p.add_argument('--current',action='store_true');args=p.parse_args()
base=Path(__file__).resolve().parent;root=base.parents[3]
manifest=json.loads((base/'manifest.json').read_text(encoding='utf-8'))
archive=base/'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest()==manifest['archive_sha256']
with zipfile.ZipFile(archive) as source:
    assert set(source.namelist())==set(manifest['artifacts'])
    for name,expected in manifest['artifacts'].items():
        data=source.read(name)
        assert len(data)==expected['bytes'] and hashlib.sha256(data).hexdigest()==expected['sha256'],name
if args.current:
    for name,expected in manifest['sources'].items():
        assert hashlib.sha256((root/name).read_bytes()).hexdigest()==expected,name
print('Verified',len(manifest['artifacts']),'artifacts;',len(manifest['sources']),'source snapshots; current=',args.current)
