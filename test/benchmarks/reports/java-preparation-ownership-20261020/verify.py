"""Verify retained Java ownership evidence without claiming a global qualification."""
import hashlib
import json
from pathlib import Path
from zipfile import ZipFile

folder = Path(__file__).resolve().parent
proof = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
path = folder / proof['archive']['file']
assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
assert all(stage['exit'] == 0 for stage in proof['stages'])
assert len(proof['reference']['reference_failures']) == 2
assert proof['reference']['source_identical_to_reference']
assert proof['reference']['policy_identical_to_reference_before_fix']
with ZipFile(path) as archive:
    assert set(archive.namelist()) == set(proof['manifest'])
    for name, digest in proof['manifest'].items():
        assert hashlib.sha256(archive.read(name)).hexdigest() == digest
    old = json.loads(archive.read('reference/internal-packages.json'))['packages']
    new = json.loads(archive.read('candidate/bindings/java/internal-packages.json'))['packages']
    assert set(old) == set(new)
    for owner in old:
        added = {'execution', 'motion.constraints'} if owner == 'motion.schedule' else set()
        assert set(new[owner]) == set(old[owner]) | added
    assert b'Ran 14 tests' in archive.read('contracts.log')
    assert archive.read('contracts.log').strip().endswith(b'OK')
    assert b'Java transport boundaries passed' in archive.read('repository.log')
    assert b'Java type qualifications confined to imports' in archive.read('imports.log')
print('Verified: two missing Java dependency declarations, 14 contracts and repository/import audits')
