"""Read-only verification of the retained, targeted controller evidence."""
from pathlib import Path
import argparse
import csv
import hashlib
import io
import json
import lzma
import math
import struct
import tarfile


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]


def digest(data):
    return hashlib.sha256(data).hexdigest()


def read(archive, name):
    return archive.extractfile(name).read()


def document(archive, name):
    return json.loads(read(archive, name))


def open_archive(data):
    # Each retained archive is bounded by its collection owner. Decompress once
    # in memory: repeated seeks through xz otherwise replay decompression.
    return tarfile.open(fileobj=io.BytesIO(lzma.decompress(data)), mode='r:')


def verify_manifest(archive):
    manifest = document(archive, 'MANIFEST.json')
    assert set(archive.getnames()) == set(manifest) | {'MANIFEST.json'}
    for name, expected in manifest.items():
        data = read(archive, name)
        assert len(data) == expected['bytes'] and digest(data) == expected['sha256'], name
    return manifest


def single_receipt(archive, name):
    matches = [n for n in archive.getnames() if n.startswith(name) and n.endswith('/regression.json')]
    assert len(matches) == 1
    return document(archive, matches[0])


def f32(value):
    return struct.unpack('f', struct.pack('f', float(value)))[0]


def audit_trace(data, report):
    profile = report['scene']['actors'][0]['profile']
    limits = [profile['maximumSpeed'], min(profile['maximumAcceleration'], profile['maximumDeceleration']),
              profile['maximumJerk']]
    previous = [0., 0., 0.]
    step = f32(report['time_step_s'])
    frames = 0
    for frames, row in enumerate(csv.DictReader(io.StringIO(data.decode())), 1):
        assert int(row['step']) == frames
        velocity = [f32(row[k]) for k in ['vx', 'vy', 'vz']]
        acceleration = [f32(row[k]) for k in ['ax', 'ay', 'az']]
        jerk = [f32(f32(a-b)/step) for a, b in zip(acceleration, previous)]
        for values, limit in zip([velocity, acceleration, jerk], limits):
            norm = math.hypot(*values)
            assert math.isfinite(norm) and norm <= limit, (norm, limit)
        previous = acceleration
    return frames


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    q = json.loads((HERE/'qualification.json').read_text())
    data = (HERE/'evidence.tar.xz').read_bytes()
    assert len(data) == q['archive_bytes'] and digest(data) == q['archive_sha256']
    assert digest((HERE/'arrival-speed.png').read_bytes()) == q['image_sha256']
    with open_archive(data) as archive:
        manifest = verify_manifest(archive)
        assert sum(v['bytes'] for v in manifest.values()) == q['archive_raw_bytes']
        ownership = document(archive, 'owner/ownership.json')
        assert ownership['base'] == q['base']
        for name, expected in q['source_sha256_lf'].items():
            assert digest(read(archive, 'owner/source/'+name).replace(b'\r\n', b'\n')) == expected
            if args.check_source:
                assert digest((ROOT/name).read_bytes().replace(b'\r\n', b'\n')) == expected
        for name, expected in ownership['source_sha256_lf'].items():
            assert digest(read(archive, 'owner/original/'+name).replace(b'\r\n', b'\n')) == expected
            if args.check_source and name not in q['source_sha256_lf']:
                assert digest((ROOT/name).read_bytes().replace(b'\r\n', b'\n')) == expected
        # Existing journey bodies/assertions are unchanged: the test diff adds
        # preparation cases and their invocation without deleting an old line.
        test = 'native/tests/controller_lookahead_tests.cpp'
        old_lines = read(archive, 'owner/original/'+test).decode().splitlines()
        new_lines = iter(read(archive, 'owner/source/'+test).decode().splitlines())
        for line in old_lines:
            assert any(candidate == line for candidate in new_lines), line
        receipts = {key: document(archive, name) for key, name in q['receipts'].items()}
        assert not receipts['red']['passed']
        assert next(s for s in receipts['red']['stages'] if s['name'] == 'build')['passed']
        assert receipts['candidate']['passed'] and receipts['windows-direct']['passed']
        red_log = read(archive, q['receipts']['red'].replace('regression.json', 'tests.log')).decode()
        assert 'prepared_approach_cases=192 amplification_violations=80 facing_violations=40' in red_log
        assert receipts['red']['selection']['tests'] == ['controller-lookahead']
        linux = open_archive(read(archive, 'owner/linux-evidence.tar.xz'))
        with linux:
            verify_manifest(linux)
            linux_receipt = single_receipt(linux, 'development/')
            assert linux_receipt['passed']
            assert len(linux_receipt['selection']['tests']) == 16
            assert set(linux_receipt['selection']['tests']) == set(receipts['windows-direct']['selection']['tests'])
            metadata = document(linux, 'results.json')
            assert metadata['metadata_restored'] and metadata['tools_before'] == metadata['tools_after']
            assert metadata['within_collection_limit']
            for stage in ['development', '0-strict', '0-cognitive', '1-strict', '1-cognitive']:
                assert metadata['stages'][stage]['exit'] == 0
            for log in [read(archive, 'owner/windows-direct-LastTest.log').decode(), read(linux, 'LastTest.log').decode()]:
                for token in ['prepared_approach_cases=192 amplification_violations=0 facing_violations=0',
                              'anchored_approach_journeys=576',
                              'filtered_step_progress_cases=36 geometric_refusals=48 limited_envelope_controls=36']:
                    assert token in log
                assert log.count('physical_lookahead_journeys=96 stop_resume_cycles=192 oracle_guard_frames=6') == 4
            comparison = document(archive, 'owner/recast-comparison.json')
            parent_data = (ROOT/comparison['parent_archive']).read_bytes()
            assert digest(parent_data) == comparison['parent_sha256']
            with open_archive(parent_data) as parent:
                with open_archive(read(parent, 'owner/linux-final.tar.xz')) as parent_linux:
                    for platform in ['windows', 'linux']:
                        rows = comparison['platforms'][platform]['cases']
                        assert len(rows) == 32
                        arrivals = 0
                        for row in rows:
                            name = row['case']
                            before = document(parent, 'windows/recast/'+name) if platform == 'windows' else document(parent_linux, 'outputs/recast/'+name)
                            source = archive if platform == 'windows' else linux
                            prefix = 'windows-cache/tools/editor/route-trace-contracts/' if platform == 'windows' else 'outputs/recast/'
                            after = document(source, prefix+name)
                            a, b = before['agents'][0], after['agents'][0]
                            assert before['scene'] == after['scene'] and a['route'] == b['route']
                            assert not b['body_failed'] and not after['error']
                            assert a['navigation'] == b['navigation'] == row['after'] == row['before']
                            arrivals += b['navigation'] == 'succeeded'
                            assert audit_trace(read(source, prefix+name.replace('.json', '.csv')), after) == row['trace']['frames']
                        assert arrivals == 24
            for platform in ['windows', 'linux']:
                for mode in [0, 7, 8]:
                    log = read(archive, f'owner/physical-{mode}.log').decode() if platform == 'windows' else read(linux, f'physical-{mode}.log').decode()
                    if mode == 0:
                        assert 'ground_physics_walks=0 barrier_failures=12' in log
                        assert log.count('error=physical Ground journey refused:') == 7
                        assert log.count('error=physical Ground journey did not reach') == 5
                    else:
                        assert 'ground_physics_walks=24 barrier_failures=0' in log
                seam = read(archive, 'owner/seam-open.log').decode() if platform == 'windows' else read(linux, 'seam-open.log').decode()
                assert 'observed_seam_cases=72 all_crossed=0' in seam
                assert seam.count('Seam remains unconsumed:') == 36
        before = list(csv.DictReader(io.StringIO(read(archive, 'owner/baseline-steps.csv').decode())))
        after = list(csv.DictReader(io.StringIO(read(archive, 'owner/steps.csv').decode())))
        assert len(before) == 520 and before[-1]['valid'] == '0'
        assert len(after) == 598 and after[-1]['valid'] == '1'
        assert all(f32(after[-1][k]) == 0 for k in ['vx', 'vy', 'vz'])
        assert math.hypot(f32(after[-1]['x'])-9.5, f32(after[-1]['y'])+2.5, f32(after[-1]['z'])-2) <= .0125
        assert document(archive, 'owner/probe.json')['fixture']['exit'] == 0
        render = document(archive, 'owner/render.json')
        assert render['image_sha256'] == q['image_sha256']
        assert digest(read(archive, 'owner/measured-speed.csv')) == render['source_sha256']
    print('Evidence verified: red/green192,16 direct contracts/OS,32 Recast/OS, retained physical refusals; no global qualification.')


if __name__ == '__main__':
    main()
