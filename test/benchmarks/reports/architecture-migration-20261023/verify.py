from pathlib import Path
import argparse
import hashlib
import json

parser = argparse.ArgumentParser()
parser.add_argument('--current', action='store_true')
args = parser.parse_args()
folder = Path(__file__).resolve().parent
proof = json.loads((folder / 'qualification.json').read_text())
assert proof['passed'] and len(proof['families']) == 16 and len(proof['sources']) == 38
assert len(proof['dependencies']) == 8 and all(r['passed'] for r in proof['unchanged'])
assert proof['cbs_families'] == ['exact0', 'boundedArrival1'] and proof['retired_cbs_identity'] == 2
assert len(proof['remaining_quality']) == 5
for row in proof['dependencies']:
    target = folder.parent / row['report']
    assert hashlib.sha256((target / 'evidence.zip').read_bytes()).hexdigest() == row['archive_sha256']
    assert hashlib.sha256((target / 'qualification.json').read_bytes()).hexdigest() == row['metadata_sha256']
    assert row['exit_code'] == 0
    assert hashlib.sha256((folder / row['log']).read_bytes()).hexdigest() == row['log_sha256']
if args.current:
    for source, digest in proof['sources'].items():
        assert hashlib.sha256((folder.parents[3] / source).read_bytes().replace(b'\r\n', b'\n')).hexdigest() == digest, source
print('Verified identified architecture migration: eight qualified units, sixteen owner families, '
      'thirty-eight source anchors. Global ARCH/PLAN debts and the paused overall objective remain explicit.')
