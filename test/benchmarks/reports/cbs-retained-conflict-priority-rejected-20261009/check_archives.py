"""Check GNU/BSD ar payloads without extracting or executing objects."""
from pathlib import Path
import hashlib
import json

root = Path.cwd()
out = root / 'build/cbs-refinement-ablation-20261009'

def members(path):
    result, names = [], b''
    with path.open('rb') as archive:
        assert archive.read(8) == b'!<arch>\n'
        while header := archive.read(60):
            assert len(header) == 60 and header[58:] == b'`\n'
            name = header[:16].decode('ascii').strip()
            size = int(header[48:58])
            value = archive.read(size)
            assert len(value) == size
            if size % 2:
                assert archive.read(1) == b'\n'
            if name == '//':
                names = value
            elif name in ('/', '/SYM64/'):
                continue
            else:
                if name.startswith('#1/'):
                    extent = int(name[3:])
                    name, value = value[:extent].decode('utf-8').rstrip('\x00'), value[extent:]
                elif name.startswith('/'):
                    start = int(name[1:])
                    name = names[start:names.index(b'/\n', start)].decode('utf-8')
                else:
                    name = name.rstrip('/')
                result.append((name, hashlib.sha256(value).hexdigest()))
    return result

baseline = members(root / 'build/Windows/editor/native/librgn_native.a')
checks = []
for folder in ('probe', 'unary-probe', 'canonical-probe', 'ees-ties-probe', 'model-probe-probe', 'bound-profile-probe'):
    trial = members(out / folder / 'librgn_native.a')
    assert len(trial) == len(baseline)
    assert [name for name, _ in trial] == [name for name, _ in baseline]
    changed = [left[0] for left, right in zip(baseline, trial, strict=True) if left != right]
    assert changed == ['navigation_cbs_reservations.cpp.obj'], changed
    checks.append({'probe': folder, 'members': len(trial), 'changed_payloads': changed,
                   'comparison_baseline': 'db4bf9ad; original runner hashes retained separately'})
(out / 'archive-isolation.json').write_text(json.dumps(checks, indent=2) + '\n')
print(json.dumps(checks, indent=2))
