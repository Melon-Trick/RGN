from pathlib import Path
import hashlib
import json
import subprocess
import sys
import tempfile

binary, source = map(Path, sys.argv[1:])
folder = Path(tempfile.mkdtemp(prefix='rgn-zero-delta-metric-'))
with (folder / 'run.log').open('w') as output:
    result = subprocess.run([str(binary), str(source), str(folder / 'report.json'), '1800'], stdout=output, stderr=subprocess.STDOUT, timeout=120)
assert result.returncode in (0, 3)
data = json.loads((folder / 'report.json').read_text())
assert data['navigation'] == 'succeeded'
assert all(a['arrival_s'] is not None for a in data['agents'])
catalog = data['reservations']['catalog_result']
work = catalog.pop('expansions')

def functional(value):
    if isinstance(value, dict):
        return {key: functional(item) for key, item in value.items() if not key.endswith(('_ms', '_ns', '_us'))}
    if isinstance(value, list):
        return [functional(item) for item in value]
    return value

print('semantic_digest=' + str(int(hashlib.sha256(json.dumps(functional(data), sort_keys=True, separators=(',', ':')).encode()).hexdigest(), 16)))
print('cbs_work_units=' + str(work))
print('catalog_search_bytes=' + str(catalog['search_bytes']))
print('catalog_preparation_bytes=' + str(catalog['preparation_bytes']))
print('recovery_ms=' + str(data['reservations']['recovery_ms']))
