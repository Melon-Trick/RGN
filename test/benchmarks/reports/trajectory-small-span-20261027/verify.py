"""Verify the retained sampler scope; no global trajectory qualification."""
from pathlib import Path
import argparse
import hashlib
import json
import struct
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument('--check-source', action='store_true')
args = parser.parse_args()
folder = Path(__file__).parent
root = folder.resolve().parents[3]
q = json.loads((folder / 'qualification.json').read_text())
archive = folder / 'evidence.zip'
assert hashlib.sha256(archive.read_bytes()).hexdigest() == q['archive_sha256']


def decode(data):
    offset = 0
    floats = 0
    rows = []
    for _ in range(360):
        first = offset
        header = struct.unpack_from('<6I', data, offset)
        offset += 24
        for _ in range(header[5] * 7 + 17 if header[4] == 0 else 0):
            flag = struct.unpack_from('<I', data, offset)[0]
            assert flag in (0, 1)
            offset += 4
            if flag:
                offset += 48
                floats += 12
        rows.append(data[first:offset])
    assert offset == len(data)
    return rows, floats


with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    for name, receipt in q['reports'].items():
        result = json.loads(z.read(receipt['path']))
        assert result['passed'] == (name != 'before')
        assert result['selected_tests'] == receipt['tests']
        assert len(receipt['tests']) == (6 if name.startswith('consumers-') else 2)
    before = [json.loads(x) for x in z.read('before-rows.jsonl').decode().splitlines()]
    after = [json.loads(x) for x in z.read('rows.jsonl').decode().splitlines()]
    assert len(before) == len(after) == 1440
    assert sum(x['missing_span'] for x in before) == 4320
    assert sum(x['missing_arc'] for x in before) == 4320
    assert all(x['status'] == 0 for x in before)
    assert all(x['status'] == 0 and x['missing_span'] == x['missing_arc'] == 0
               and x['endpoint_error_per_scale'] == x['midpoint_error_per_scale'] == 0
               and x['normalized_end'] == 1 for x in after)
    reference = [json.loads(x) for x in z.read('curvature-linux/reference.jsonl').decode().splitlines()]
    candidate = [json.loads(x) for x in z.read('curvature-linux/candidate.jsonl').decode().splitlines()]
    assert len(reference) == len(candidate) == 30
    assert sum(x['passed'] for x in reference) == 6
    assert all(x['passed'] for x in candidate)
    a, n = decode(z.read('fields-linux/reference.bin'))
    b, m = decode(z.read('fields-linux/candidate.bin'))
    assert a == b and n == m == 149040
    strict = json.loads(z.read('strict/result.json'))
    assert len(strict) == 2 and all(x['exit_code'] == 0 for x in strict)
    memory = z.read('memory/memcheck.log').decode()
    assert '57,669 allocs, 57,669 frees' in memory
    assert 'in use at exit: 0 bytes' in memory and 'ERROR SUMMARY: 0 errors' in memory
    benchmark = json.loads(z.read('benchmark/regression.json'))
    timing = benchmark['benchmarks']['trajectory']['timing']
    assert benchmark['passed'] and timing['passed'] and timing['reference_control']['passed']
    assert all(len(x) == 8 for x in benchmark['benchmarks']['trajectory']['samples'].values())
    assert hashlib.sha256(z.read('reference/sampling-before.o')).hexdigest() == benchmark['inputs']['old_owner_sha256']
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256(z.read('sources/after/' + name)).hexdigest() == sha
cleanup = json.loads((folder / 'cleanup.json').read_text())
assert cleanup['total_logical_bytes_removed'] == sum(x['removed_bytes'] for x in cleanup['units'])
for unit, report_name in zip(cleanup['units'], ['trajectory-small-span-20261027',
                                             'trajectory-knot-continuity-20261026']):
    retained = folder.parent / report_name / 'evidence.zip'
    assert hashlib.sha256(retained.read_bytes()).hexdigest() == unit['archive_sha256']
    assert unit['logical_bytes_before'] - unit['logical_bytes_after'] == unit['removed_bytes']
    assert sum(x['bytes'] for x in unit['retired']) == unit['removed_bytes']
    with zipfile.ZipFile(retained) as z:
        for item in unit['retired']:
            if item['archive_entry']:
                assert hashlib.sha256(z.read(item['archive_entry'])).hexdigest() == item['sha256']
if args.check_source:
    for name, sha in q['source_sha256'].items():
        assert hashlib.sha256((root / name).read_bytes()).hexdigest() == sha, name
print('Verified: 1440 straight + 30 analytic variants/OS; six direct contracts/OS; '
      '360 curves/149040 bit-identical fields; strict, memory and targeted benchmark. '
      'Global continuity remains open.')
