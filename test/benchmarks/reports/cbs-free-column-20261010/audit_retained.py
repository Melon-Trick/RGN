"""Audit retained artifacts without running a solver or producing a timing verdict."""
import hashlib
import json
import zipfile
from pathlib import Path
root = Path(__file__).resolve().parent
receipt = json.loads((root / 'receipt.json').read_text())
manifest = json.loads((root / 'manifest.json').read_text())
def stable(value):
    if isinstance(value, dict):
        return {k:stable(v) for k,v in value.items() if not k.endswith(('_ms', '_ns'))}
    if isinstance(value, list):
        return [stable(v) for v in value]
    return value
for archive in ['evidence', 'producers']:
    assert hashlib.sha256((root / (archive+'.zip')).read_bytes()).hexdigest() == receipt[archive+'_zip_sha256']
with zipfile.ZipFile(root / 'evidence.zip') as archive:
    assert set(archive.namelist()) == set(manifest)
    for key, digest in manifest.items():
        assert hashlib.sha256(archive.read(key)).hexdigest() == digest, key
    bounded = exact = arrivals = 0
    comparisons = sorted(key for key in manifest if key.startswith('large/') and key.endswith('/comparison.json'))
    assert len(comparisons) == 18
    for key in comparisons:
        folder = key.removesuffix('/comparison.json')
        reference = json.loads(archive.read(folder+'/reference/report.json'))
        candidate = json.loads(archive.read(folder+'/candidate/report.json'))
        mode = candidate['reservations']['cbs']['search_algorithm']
        same = stable(reference) == stable(candidate)
        assert json.loads(archive.read(key))['functional_equal'] == same
        if mode == 'bounded_arrival':
            assert same and candidate['navigation'] == 'succeeded'
            arrived = sum(a['arrival_s'] is not None for a in candidate['agents'])
            assert arrived == len(candidate['agents'])
            bounded += 1
            arrivals += arrived
        else:
            assert mode == 'exact' and candidate['navigation'] == reference['navigation'] == 'failed'
            assert all(data['reservations']['catalog_result']['expansions'] == 1000000 for data in [reference,candidate])
            exact += 1
    assert (bounded, exact, arrivals) == (10,8,216)
    assert json.loads(archive.read('production-corpus-receipt.json'))['all_fields_equal']
    assert json.loads(archive.read('red-green.json'))['passed']
    assert json.loads(archive.read('observer-receipt.json'))['mutation_refused']
    assert json.loads(archive.read('historical-benchmarks/navigation-engine-gate/regression.json'))['passed']
print('Retained audit passed: 36 large reports; bounded 10/10, 216 arrivals; exact 8 quota refusals; hashes verified.')
