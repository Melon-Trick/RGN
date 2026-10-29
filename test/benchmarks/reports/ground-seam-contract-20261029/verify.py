"""Read retained negative evidence and the unchanged default contract; no rebuild."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def manifest(a):
    expected = json.load(a.extractfile('MANIFEST.json'))
    assert set(a.getnames()) == set(expected) | {'MANIFEST.json'}
    for name, value in expected.items():
        assert a.getmember(name).size == value['bytes']
        assert hashlib.file_digest(a.extractfile(name), 'sha256').hexdigest() == value['sha256']


def verify(folder, current=False):
    root = folder.parents[3]
    q = json.loads((folder / 'qualification.json').read_text())
    raw = (folder / 'evidence.tar.xz').read_bytes()
    assert sha(raw) == q['archive_sha256'] and len(raw) == q['archive_bytes']
    with tarfile.open(fileobj=io.BytesIO(raw)) as a:
        manifest(a)
        read = lambda n: a.extractfile('owner/' + n).read()
        restored = json.loads(read('production-restored.json'))
        for name, value in restored.items():
            original = read('original/' + name).replace(b'\r\n', b'\n')
            assert value['same_as_original'] and sha(original) == value['sha256_lf']
            if current:
                assert sha((root / name).read_bytes().replace(b'\r\n', b'\n')) == value['sha256_lf']
        source = read('final-source.cpp').replace(b'\r\n', b'\n')
        assert sha(source) == q['source_sha256_lf']
        if current:
            assert sha((root / q['source_name']).read_bytes().replace(b'\r\n', b'\n')) == q['source_sha256_lf']
        original = read('original/' + q['source_name']).replace(b'\r\n', b'\n')
        tail = source[source.index(b'int main('):]
        tail = tail.replace(b'    if (argc == 2 && std::string_view(argv[1]) == "--seam-only")\n'
                            b'        return observedSeamContracts() ? EXIT_SUCCESS : EXIT_FAILURE;\n', b'')
        assert tail == original[original.index(b'int main('):], 'Existing default assertions changed'
        receipt = lambda k: json.loads(a.extractfile(q['receipts'][k]).read())
        final = receipt('windows-probe-final')
        assert final['passed'] and final['selected_tests'] == ['rgn.controller-frontier']
        known = json.loads(read('windows-known-limit.json'))
        assert known['exit'] == 1 and known['unconsumed'] == 36
        log = read('windows-known-limit.log')
        assert b'observed_seam_cases=72 all_crossed=0' in log and log.count(b'Seam remains unconsumed') == 36
        assert log.count(b'translated=0') == 36 and b'translated=1' not in log
        baseline = receipt('baseline-windows')
        assert not baseline['passed'] and baseline['selected_tests'] == ['rgn.controller-lookahead']
        baseline_inputs = json.loads(read('baseline-result.json'))['source_sha256_lf']
        assert all(baseline_inputs[n] == v['sha256_lf'] for n, v in restored.items())
        baseline_log = a.extractfile(q['receipts']['baseline-windows'].replace('regression.json', 'tests.log')).read()
        assert b'Approach: shape=2 points=128 scale=0.5 vertical=0 reversed=0 reach=0.25 dt=0.015625 prediction=0' in baseline_log
        assert b'every observed frame needs a certified command; no retry on refusal' in baseline_log
        comparison = json.loads(read('recast-rejection-comparison.json'))
        assert sha((root / comparison['parent']).read_bytes()) == comparison['parent_sha256']
        assert comparison['before_arrivals'] == 24 and comparison['prototype_arrivals'] == 23
        assert comparison['lost'] == ['recast-7-1-1.json'] and len(comparison['cases']) == 32
        assert all(c['scene_equal'] and c['route_equal'] for c in comparison['cases'])
        for phase in ['rejected-binary32', 'rejected-unconsumed-float']:
            result = json.loads(read(phase + '/recast-7-1-1.json'))
            assert result['agents'][0]['navigation'] == 'failed'
            assert result['agents'][0]['first_failure']['code'] == 'stalled'
        assert receipt('windows-final')['passed'] and len(receipt('windows-final')['selected_tests']) == 15
        assert receipt('windows-unconsumed-float')['passed'] and len(receipt('windows-unconsumed-float')['selected_tests']) == 3
        # Green aggregate tests do not erase either raw failed route above.
        with tarfile.open(fileobj=io.BytesIO(read('linux-probe.tar.xz'))) as linux:
            manifest(linux)
            lr = lambda n: linux.extractfile(n).read()
            r = json.loads(lr('results.json'))
            assert r['tools_before'] == r['tools_after']
            assert r['stages']['development']['exit'] == r['stages']['strict']['exit'] == r['stages']['cognitive']['exit'] == 0
            assert r['stages']['known-seam-limit']['exit'] == 1
            assert lr('known-seam-limit.log').count(b'Seam remains unconsumed') == 36
            assert b'observed_seam_cases=72 all_crossed=0' in lr('known-seam-limit.log')
            result = json.loads(lr(next(n for n in linux.getnames() if n.startswith('development/') and n.endswith('regression.json'))))
            assert result['passed'] and result['selected_tests'] == ['rgn.controller-frontier']
            for platform_log in [read('windows-probe-final-LastTest.log'), lr('LastTest.log')]:
                assert b'ground_frontier_arrivals=24 braking_prefix_holds=0' in platform_log
                assert b'filtered_step_progress_cases=36 geometric_refusals=48 limited_envelope_controls=36' in platform_log
        for os in ['windows', 'linux']:
            r = json.loads(read('restored-' + os + '.json'))
            assert r['exit'] == 0 and not r['tests_executed']
    storage_file = folder / 'storage.json'
    if storage_file.exists():
        s = json.loads(storage_file.read_text(encoding='utf-8-sig'))
        assert s['archive_verified'] and not s['owner_remaining'] and not s['vhd_contraction_claimed']
        assert s['owner_files_removed'] == q['owner_files'] and s['owner_bytes_removed'] == q['raw_bytes']
        assert s['cache_files_removed'] == len(q['cache_files'])
    print('Default controller contract preserved/OS; opt-in probe retains36/72 limits. Original lookahead failure reproduced; unsafe captures withdrawn, production unchanged.')


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('--check-source', action='store_true')
    verify(Path(__file__).resolve().parent, p.parse_args().check_source)
