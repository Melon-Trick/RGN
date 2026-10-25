"""Retire only the completed Linux log mirror after archive-byte verification."""
from pathlib import Path
import hashlib
import json
import os
from zipfile import ZipFile

root=Path.cwd()
base=Path(__file__).resolve().parent
report=root/'test/benchmarks/reports/sdk-consumer-qualification-20261025'
with ZipFile(report/'evidence.zip') as archive:
    result=json.loads(archive.read('linux/results.json'))
source=Path(result['output'])
assert result['passed'] and source.parent==Path('/tmp')
assert source.name.startswith('rgn-sdk-consumers-20261025-') and not source.is_symlink()
assert source.resolve()==source
for process in Path('/proc').iterdir():
    if not process.name.isdecimal() or int(process.name)==os.getpid():
        continue
    try:
        command=(process/'cmdline').read_bytes().replace(b'\0',b' ').decode(errors='replace')
        cwd=os.readlink(process/'cwd')
        executable=os.readlink(process/'exe')
    except (FileNotFoundError,PermissionError,ProcessLookupError):
        continue
    assert str(source) not in command and not cwd.startswith(str(source)) and not executable.startswith(str(source)), process
paths=sorted(source.rglob('*'))
assert all(not p.is_symlink() for p in paths)
files=[p for p in paths if p.is_file()]
sha=lambda data:hashlib.sha256(data).hexdigest()
receipt=dict(path=str(source),removed=False,files={})
with ZipFile(report/'evidence.zip') as archive:
    expected={name[6:] for name in archive.namelist() if name.startswith('linux/')}
    assert {p.relative_to(source).as_posix() for p in files}==expected
    for p in files:
        name=p.relative_to(source).as_posix()
        data=p.read_bytes()
        assert data==archive.read('linux/'+name), name
        receipt['files'][name]=dict(bytes=len(data),sha256=sha(data))
receipt['bytes']=sum(v['bytes'] for v in receipt['files'].values())
destination=report/'retirement-linux.json'
destination.write_bytes((json.dumps(receipt,indent=2)+'\n').encode())
for p in files:
    assert sha(p.read_bytes())==receipt['files'][p.relative_to(source).as_posix()]['sha256']
    p.unlink()
for p in sorted((p for p in paths if p.is_dir()),key=lambda p:len(p.parts),reverse=True):
    p.rmdir()
source.rmdir()
receipt['removed']=True
destination.write_bytes((json.dumps(receipt,indent=2)+'\n').encode())
print(json.dumps(dict(removed=True,files=len(files),logical_linux_bytes=receipt['bytes'])))
