"""Retire only authenticated outputs of this closed, bounded regression unit."""
from pathlib import Path
import hashlib
import json
import lzma
import os
import shutil
import tarfile
import tempfile


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def main():
    report = Path(__file__).resolve().parent
    root = report.parents[3]
    linux = os.name != 'nt'
    platform = 'linux' if linux else 'windows'
    index = json.loads((report / 'archive.json').read_bytes())
    archive_path = report / index['archive']
    assert sha(archive_path.read_bytes()) == index['sha256']
    expected = {}
    with tarfile.open(archive_path, 'r:xz') as archive:
        def extract(name):
            return archive.extractfile(index['files'][name]['member']).read()

        for name in index['files']:
            if not name.endswith(f'-{platform}/reports.json'):
                continue
            manifest = json.loads(extract(name))
            prefix = name.removesuffix('reports.json')
            for row in manifest['rows'].values():
                entry = index['files'][prefix + row['retained']]
                raw = extract(prefix + row['retained'])
                if not entry['expanded_lzma']:
                    raw = lzma.decompress(raw)
                assert len(raw) == row['bytes'] and sha(raw) == row['sha256']
                expected.setdefault(Path(row['path']), set()).add(row['sha256'])
    base = Path('/tmp/rgn-studio-direct-rgn') if linux else root / 'build/Windows/editor/tools/editor'
    allowed = {(base / name).resolve() for name in ['intent-step-contracts', 'intent-step-stopping-contracts']}
    removed = []
    for path, digests in sorted(expected.items()):
        assert path.resolve().parent in allowed, path
        assert not path.is_symlink()
        if path.is_file():
            raw = path.read_bytes()
            assert sha(raw) in digests, path
            removed.append({'path': str(path), 'bytes': len(raw), 'sha256': sha(raw)})
            path.unlink()
    for path in allowed:
        if path.is_dir() and not any(path.iterdir()):
            path.rmdir()
    owner = (Path('/tmp/rgn-stopping-command-diagnostic-20261103') if linux
             else root / 'build/stopping-command-diagnostic-20261103')
    expected_owner = owner.resolve()
    owner_name = 'rgn-stopping-command-diagnostic-20261103' if linux else 'stopping-command-diagnostic-20261103'
    assert expected_owner.name == owner_name, str(expected_owner)
    assert expected_owner.parent == (Path('/tmp').resolve() if linux else (root / 'build').resolve()), str(expected_owner)
    scratch = []
    paths = sorted(owner.rglob('*')) if owner.exists() else []
    for path in paths:
        assert path.resolve().is_relative_to(expected_owner) and not path.is_symlink()
        if path.is_file():
            name = path.relative_to(owner).as_posix()
            raw = path.read_bytes()
            entry = index['files'][name]
            assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256'], name
            scratch.append({'path': name, 'bytes': len(raw), 'sha256': sha(raw)})
    for row in scratch:
        (owner / row['path']).unlink()
    for path in sorted((p for p in paths if p.is_dir()), key=lambda p: len(p.parts), reverse=True):
        path.rmdir()
    if owner.is_dir():
        owner.rmdir()
    facts = {'platform': platform, 'archive_sha256': index['sha256'],
             'outputs': removed, 'scratch': scratch,
             'output_bytes_retired': sum(row['bytes'] for row in removed),
             'scratch_bytes_retired': sum(row['bytes'] for row in scratch),
             'free_bytes_after': shutil.disk_usage(root).free,
             'build_trees_retained': True}
    destination = report / f'storage-{platform}.json'
    if linux:
        temporary = Path(tempfile.gettempdir()) / 'rgn-nominal-support-storage-linux.json'
        temporary.write_text(json.dumps(facts, indent=2) + '\n', encoding='utf-8')
        shutil.copyfile(temporary, destination)
        temporary.unlink()
    else:
        destination.write_text(json.dumps(facts, indent=2) + '\n', encoding='utf-8')
    print(platform, len(removed), 'outputs retired;', facts['output_bytes_retired'],
          'output bytes;', facts['scratch_bytes_retired'], 'scratch bytes')


if __name__ == '__main__':
    main()
