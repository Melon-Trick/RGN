"""Retire only this task's closed scratch after archive/payload verification."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
name = 'ground-selection-ablation-20261103'
owner = ROOT / 'build' / name if os.name == 'nt' else Path('/tmp/rgn-' + name)
expected = ROOT.resolve() / 'build' / name if os.name == 'nt' else Path('/tmp/rgn-' + name)
assert owner.resolve() == expected and not owner.is_symlink()
manifest = json.loads((HERE / 'manifest.json').read_text(encoding='utf-8'))
assert hashlib.sha256((HERE / 'evidence.tar.xz').read_bytes()).hexdigest() == manifest['archive_sha256']
entries = {e['path']: e for e in manifest['entries']}
containers = {e['path']: e for e in manifest['expanded_containers']}
records = []
for path in owner.rglob('*') if owner.exists() else []:
    assert not path.is_symlink()
    if not path.is_file():
        continue
    relative = path.relative_to(owner).as_posix()
    if os.name != 'nt':
        # Linux scratch is a verified duplicate of the retained Windows capture.
        known = ROOT / 'build' / name / relative
        if relative == 'previous-copies.json':
            known = ROOT / 'build' / name / 'previous-linux-copies-retired.json'
        if path.name == 'four-actor-native.png':
            known = HERE / path.name
        assert known.is_file() and known.read_bytes() == path.read_bytes(), relative
    elif path.suffix == '.zip':
        original = containers[relative]
        assert path.stat().st_size == original['bytes']
        assert hashlib.sha256(path.read_bytes()).hexdigest() == original['sha256']
        with zipfile.ZipFile(path) as archive:
            for member in archive.namelist():
                if member.endswith('/'):
                    continue
                raw = archive.read(member)
                known = entries[original['prefix'] + member]
                assert len(raw) == known['bytes'] and hashlib.sha256(raw).hexdigest() == known['sha256']
    else:
        raw = path.read_bytes()
        known = entries['capture/' + relative]
        assert len(raw) == known['bytes'] and hashlib.sha256(raw).hexdigest() == known['sha256'], relative
    records.append(dict(path=relative, bytes=path.stat().st_size))
present = owner.exists()
if present:
    shutil.rmtree(owner)
platform = 'windows' if os.name == 'nt' else 'linux'
receipt = dict(path=str(owner), existed_before=present, files=len(records),
               retired_file_bytes=sum(r['bytes'] for r in records), exists_after=owner.exists())
# A completed Linux receipt is copied in one invocation; live reports stay in /tmp.
if os.name == 'nt':
    (HERE / 'storage-windows.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
else:
    temporary = Path('/tmp/rgn-temporal-merit-retirement-20261103.json')
    temporary.write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
    shutil.copyfile(temporary, HERE / 'storage-linux.json')
    temporary.unlink()
print(json.dumps(receipt))
