import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent


def members(path):
    raw = path.read_bytes()
    assert raw[:8] == b'!<arch>\n'
    position, names, result = 8, b'', {}
    while position < len(raw):
        header = raw[position:position + 60]
        assert len(header) == 60 and header[58:] == b'`\n'
        name = header[:16].decode('ascii').strip()
        size = int(header[48:58])
        data = raw[position + 60:position + 60 + size]
        assert len(data) == size
        if name == '//':
            names = data
        elif name != '/':
            if name.startswith('/'):
                offset = int(name[1:])
                name = names[offset:names.index(b'/\n', offset)].decode('utf-8')
            else:
                name = name.removesuffix('/')
            assert name not in result
            result[name] = hashlib.sha256(data).hexdigest()
        position += 60 + size + size % 2
    assert position == len(raw)
    return result


reference = members(ROOT / 'build/Windows/editor/native/librgn_native.a')
rows = []
for role, path in [('observer', OUT / 'librgn_native.a'),
                   ('stronger_floor', OUT / 'stronger-floor/librgn_native.a')]:
    candidate = members(path)
    assert candidate.keys() == reference.keys()
    changed = [name for name in reference if reference[name] != candidate[name]]
    assert changed == ['navigation_cbs_reservations.cpp.obj'], changed
    rows.append({'role': role, 'members': len(reference),
                 'unchanged_objects': len(reference) - 1, 'changed_objects': changed,
                 'object_sha256': candidate[changed[0]]})
receipt = {'passed': True, 'method': 'GNU ar member payload SHA256; symbol/name tables excluded',
           'rows': rows}
(OUT / 'archive-identity.json').write_text(json.dumps(receipt, indent=2), encoding='utf-8')
print(json.dumps(receipt))
