"""Retire only closed scratch authenticated by this report's lossless archive."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import tarfile
import tempfile


def main():
    report = Path(__file__).resolve().parent
    root = report.parents[3]
    index = json.loads((report / 'archive.json').read_bytes())
    archive = report / index['archive']
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == index['sha256']
    # Validate raw inputs as well as the container before any retirement.
    with tarfile.open(archive, 'r:xz') as stream:
        for name, entry in index['files'].items():
            raw = stream.extractfile(name).read()
            assert len(raw) == entry['bytes'] and hashlib.sha256(raw).hexdigest() == entry['sha256']
    linux = os.name != 'nt'
    owner_name = 'rgn-nominal-support-public-20261103' if linux else 'nominal-support-public-20261103'
    parent = Path('/tmp') if linux else root / 'build'
    owner = parent / owner_name
    assert owner.resolve().name == owner_name
    assert owner.resolve().parent == parent.resolve()
    files, directories = [], []
    for path in sorted(owner.rglob('*')) if owner.exists() else []:
        assert not path.is_symlink() and path.resolve().is_relative_to(owner.resolve())
        if path.is_dir():
            directories.append(path)
        else:
            name = path.relative_to(owner).as_posix()
            raw = path.read_bytes()
            entry = index['files'][name]
            assert len(raw) == entry['bytes'] and hashlib.sha256(raw).hexdigest() == entry['sha256']
            files.append({'path': name, 'bytes': len(raw), 'sha256': entry['sha256']})
    for entry in files:
        (owner / entry['path']).unlink()
    for path in sorted(directories, key=lambda value: len(value.parts), reverse=True):
        path.rmdir()
    if owner.is_dir():
        owner.rmdir()
    facts = {'platform': 'linux' if linux else 'windows', 'archive_sha256': index['sha256'],
             'files': files, 'bytes_retired': sum(entry['bytes'] for entry in files),
             'scratch_present_after': owner.exists(), 'free_bytes_after': shutil.disk_usage(root).free,
             'configured_builds_retained': True}
    output = report / ('storage-' + facts['platform'] + '.json')
    if linux:
        temporary = Path(tempfile.gettempdir()) / 'rgn-nominal-public-storage.json'
        temporary.write_text(json.dumps(facts, indent=2) + '\n', encoding='utf-8')
        shutil.copyfile(temporary, output)
        temporary.unlink()
    else:
        output.write_text(json.dumps(facts, indent=2) + '\n', encoding='utf-8', newline='\n')
    print(facts['platform'], len(files), 'files retired;', facts['bytes_retired'], 'bytes')


if __name__ == '__main__':
    main()
