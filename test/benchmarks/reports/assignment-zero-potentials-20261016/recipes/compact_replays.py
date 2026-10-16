from pathlib import Path
import hashlib
import json
import tarfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
REPORT = ROOT / 'test/benchmarks/reports/assignment-zero-potentials-20261016'
source = REPORT / 'ground-replays.zip'
target = REPORT / 'ground-replays.tar.xz'
expected = {}
with zipfile.ZipFile(source) as original, tarfile.open(target, 'w:xz', preset=3) as output:
    for entry in original.infolist():
        data = original.read(entry)
        expected[entry.filename] = hashlib.sha256(data).hexdigest()
        info = tarfile.TarInfo(entry.filename)
        info.size = len(data)
        import io
        output.addfile(info, io.BytesIO(data))
with tarfile.open(target, 'r:xz') as output:
    actual = {entry.name: hashlib.sha256(output.extractfile(entry).read()).hexdigest()
              for entry in output.getmembers() if entry.isfile()}
assert actual == expected
assert source.resolve().parent == REPORT.resolve() and source.name == 'ground-replays.zip'
source.unlink()
print('same', len(actual), 'members;', round(target.stat().st_size / 1048576, 2), 'MiB', flush=True)
