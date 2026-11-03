"""Retire this closed unit only after its report verifiers passed."""
from pathlib import Path
import hashlib
import json
import os
import shutil

OWNER = Path(__file__).resolve().parent
ROOT = OWNER.parents[1]
REPORT = ROOT / 'test/benchmarks/reports/ground-historical-current-20261103'


def regular_tree(path):
    assert not path.is_symlink()
    files = []
    for child in path.rglob('*'):
        assert not child.is_symlink() and not getattr(child, 'is_junction', lambda: False)()
        if child.is_file():
            files.append(child)
    return files


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


manifest = json.loads((REPORT / 'manifest.json').read_text())
assert sha(REPORT / 'evidence.tar.xz') == manifest['archive_sha256']
assert (REPORT / 'analysis.json').is_file()
if os.name != 'nt':
    base = Path('/tmp/rgn-ground-historical-current-20261103')
    assert base.resolve().parent == Path('/tmp') and base.name == 'rgn-ground-historical-current-20261103'
    assert {p.name for p in base.iterdir()} == {'build-linux', 'replay-linux', 'population-linux', 'visual'}
    targets = [(base, OWNER), (Path('/tmp/rgn-gui-parity-owner-20261103'), OWNER / 'gui-parity-green-linux')]
    entries = []
    for target, mirror in targets:
        assert target.resolve().parent == Path('/tmp')
        for source in regular_tree(target):
            relative = source.relative_to(target)
            copied = (REPORT / relative.name if target == base and relative.parts[0] == 'visual'
                      else mirror / relative)
            assert copied.is_file() and source.read_bytes() == copied.read_bytes(), (source, copied)
            entries.append(dict(path=str(source), bytes=source.stat().st_size, sha256=sha(source)))
    before = shutil.disk_usage('/tmp').free
    for target, _ in targets:
        shutil.rmtree(target)
        assert not target.exists()
    record = dict(platform='linux', retired_bytes=sum(e['bytes'] for e in entries),
                  retired_files=len(entries), free_bytes_before=before,
                  free_bytes_after=shutil.disk_usage('/tmp').free, payloads=entries,
                  native_build_trees_removed=False, reference_inputs_removed=False)
    temporary = Path('/tmp/rgn-ground-historical-storage-20261103.json')
    temporary.write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
    shutil.copyfile(temporary, REPORT / 'storage-linux.json')
    temporary.unlink()
else:
    assert OWNER.resolve() == (ROOT / 'build/ground-historical-current-20261103').resolve()
    assert OWNER.resolve().is_relative_to(ROOT.resolve() / 'build')
    assert (REPORT / 'storage-linux.json').is_file()
    assert not any(p.name == 'active' for p in OWNER.rglob('*') if p.is_dir())
    files = regular_tree(OWNER)
    entries = [dict(path=p.relative_to(OWNER).as_posix(), bytes=p.stat().st_size, sha256=sha(p)) for p in files]
    before = shutil.disk_usage(ROOT).free
    # Keep this exact one-off recipe beside its completed retention record.
    shutil.copyfile(Path(__file__), REPORT / 'retirement.py')
    shutil.rmtree(OWNER)
    assert not OWNER.exists()
    linux = json.loads((REPORT / 'storage-linux.json').read_text())
    record = dict(platform='windows', retired_bytes=sum(e['bytes'] for e in entries),
                  retired_files=len(entries), free_bytes_before=before,
                  free_bytes_after=shutil.disk_usage(ROOT).free, payloads=entries,
                  linux_retired_bytes=linux['retired_bytes'],
                  total_retired_bytes=sum(e['bytes'] for e in entries) + linux['retired_bytes'],
                  retained_report_bytes_before_storage_record=sum(p.stat().st_size for p in REPORT.iterdir() if p.is_file()),
                  archive_bytes=manifest['archive_bytes'], raw_payload_bytes=manifest['raw_bytes'],
                  scratch_limit_bytes=134217728, live_case_limit_bytes=134217728,
                  native_build_trees_removed=False, reference_inputs_removed=False)
    (REPORT / 'storage.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
print(json.dumps({k: v for k, v in record.items() if k != 'payloads'}), flush=True)
