"""Verify retained evidence; optionally replay the final independent safety audits."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import sys
import tarfile
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def audit_key(name):
    roots = ('containers/quality-matrix-', 'capture/variations-quality-final-',
             'capture/capsules-quality-final-', 'capture/quality-negative-windows-policy-fixed/')
    return name.startswith(roots) and name.rsplit('/', 1)[-1] in ('scene.json', 'report.json')


def check_proofs(proofs, analysis):
    images = {}
    for platform in ('windows', 'linux'):
        prefix = 'capture/quality-final-' + platform + '/'
        reports = [json.loads(raw) for name, raw in proofs.items()
                   if name.startswith(prefix) and name.endswith('/regression.json')]
        assert len(reports) == 1
        report = reports[0]
        assert report['passed'] and report['tests'] == 10
        assert all(s['passed'] for s in report['stages'])
        python_logs = [raw for name, raw in proofs.items() if name.startswith(prefix)
                       and name.endswith('/python-test_development_scopes.log')]
        assert len(python_logs) == 1 and b'Ran 25 tests' in python_logs[0]
        assert python_logs[0].rstrip().endswith(b'OK')
        tests = [raw for name, raw in proofs.items() if name.startswith(prefix) and name.endswith('/tests.log')]
        assert len(tests) == 1 and b'100% tests passed, 0 tests failed out of 10' in tests[0]
        identity = json.loads(proofs[prefix + 'identity.json'])
        images[platform] = identity['image_sha256']
        for entry in identity['inputs']:
            assert digest(proofs['capture/current/' + entry['path']]) == entry['sha256']
        matrix = json.loads(proofs['capture/quality-matrix-' + platform + '/matrix.json'])
        assert len(matrix) == 27 and sum(r['navigation_passed'] for r in matrix) == 18
        assert all(r['previous_success_preserved'] and r['safety_passed'] for r in matrix)
        assert len({r['case'] for r in matrix}) == 27
        assert all(r['image_sha256'] == identity['image_sha256'] for r in matrix)
        variants = json.loads(proofs['capture/variations-quality-final-' + platform + '/summary.json'])
        assert len(variants) == 4 and sum(r['navigation'] == 'succeeded' for r in variants) == 3
        assert sorted(r['steps'] for r in variants) == [466, 869, 869, 869]
        assert all(r['safety_passed'] and r['image_sha256'] == identity['image_sha256'] for r in variants)
        capsules = json.loads(proofs['capture/capsules-quality-final-' + platform + '/summary.json'])
        assert len(capsules) == 4 and all(r['passed'] and r['audit_supported'] for r in capsules)
        values = analysis['summary'][platform]
        assert values['matrix_passed'] == 18 and values['matrix_cases'] == 27
        assert values['safety_audits'] == 35 and values['exact_parent_behavior_except_cpu'] == 9
    assert len(analysis['platform_parity']) == 27 and all(r['exact_except_cpu'] for r in analysis['platform_parity'])
    assert len(analysis['reduced_platform_parity']) == 4 and all(r['exact_except_cpu'] for r in analysis['reduced_platform_parity'])
    red = [raw for name, raw in proofs.items() if name.startswith('capture/quality-negative-windows-policy-fixed/')
           and name.endswith('/tests.log')]
    assert len(red) == 1 and b'temporal merit preserves every projected knot' in red[0]
    review = json.loads(proofs['capture/quality-review-green-windows/summary.json'])
    assert len(review) == 4 and all(r['returncode'] == 0 for r in review)
    profile = json.loads(proofs['capture/quality-profile-linux/summary.json'])
    assert profile['returncode'] == 3 and profile['behavior_exact_except_cpu']
    assert profile['annotation_returncode'] == 0
    return images


def verify_population_controls(images, audit=None):
    original = json.loads((ROOT / 'test/benchmarks/reports/ground-historical-current-20261103/analysis.json').read_text(encoding='utf-8'))
    sources = {r['case']: r['current']['source_sha256'] for r in original['population']}
    audited = 0
    for platform in ('windows', 'linux'):
        prefix = HERE / ('population-controls-' + platform)
        manifest = json.loads(prefix.with_suffix('.json').read_text(encoding='utf-8'))
        path = prefix.with_suffix('.zip')
        assert digest(path.read_bytes()) == manifest['archive_sha256']
        assert manifest['image_sha256'] == images[platform]
        assert [r['count'] for r in manifest['rows']] == [2, 8, 16]
        with zipfile.ZipFile(path) as archive:
            assert sorted(archive.namelist()) == sorted(e['path'] for e in manifest['entries'])
            for entry in manifest['entries']:
                raw = archive.read(entry['path'])
                assert len(raw) == entry['bytes'] and digest(raw) == entry['sha256']
            for row in manifest['rows']:
                count = row['count']
                scene_raw = archive.read(str(count) + '/scene.json')
                assert digest(scene_raw) == sources[f'population-{count}-counterflow'] == row['source_sha256']
                data = json.loads(archive.read(str(count) + '/report.json'))
                assert data['steps'] == row['steps'] == {2: 864, 8: 470, 16: 446}[count]
                assert data['navigation'] == row['navigation'] == ('succeeded' if count == 2 else 'failed')
                assert row['safety_passed'] and row['image_sha256'] == images[platform]
                if audit:
                    assert audit(data, json.loads(scene_raw))['safety_passed']
                    audited += 1
    return audited


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current', action='store_true')
    parser.add_argument('--audit', action='store_true')
    args = parser.parse_args()
    manifest = json.loads((HERE / 'manifest.json').read_text(encoding='utf-8'))
    archive = HERE / 'evidence.tar.xz'
    assert archive.stat().st_size == manifest['archive_bytes'] and digest(archive.read_bytes()) == manifest['archive_sha256']
    expected = {e['path']: e for e in manifest['entries']}
    assert len(expected) == len(manifest['entries'])
    proofs, pending, seen = {}, {}, set()
    audited = 0
    if args.audit:
        sys.path[:0] = [str(ROOT / 'modules/rgn-studio/tests'), str(ROOT / 'modules/rgn-studio')]
        from crowd_audit import audit
        from upright_capsule_audit import upright_capsule_audit
    with tarfile.open(archive, 'r|xz') as stream:
        for member in stream:
            assert member.isfile() and member.name not in seen
            seen.add(member.name)
            raw = stream.extractfile(member).read()
            entry = expected[member.name]
            assert len(raw) == entry['bytes'] and digest(raw) == entry['sha256'], member.name
            name = member.name
            if name.startswith('capture/current/'):
                if args.current:
                    current = ROOT / name.removeprefix('capture/current/')
                    assert current.read_bytes().replace(b'\r\n', b'\n') == raw.replace(b'\r\n', b'\n'), name
                proofs[name] = raw
            if name.startswith('capture/sources/') and args.audit:
                source = ROOT / name.removeprefix('capture/sources/')
                assert source.read_bytes().replace(b'\r\n', b'\n') == raw.replace(b'\r\n', b'\n'), name
            if (name.startswith(('capture/quality-final-', 'capture/quality-matrix-',
                                  'capture/variations-quality-final-', 'capture/capsules-quality-final-',
                                  'capture/quality-negative-windows-policy-fixed/', 'capture/quality-review-green-windows/',
                                  'capture/quality-profile-linux/'))
                    and (name.endswith(('regression.json', 'identity.json', 'summary.json', 'matrix.json',
                                        'tests.log', 'python-test_development_scopes.log')))):
                proofs[name] = raw
            if name == 'capture/quality-analysis.json':
                assert json.loads(raw) == json.loads((HERE / 'analysis.json').read_text(encoding='utf-8'))
            if args.audit and audit_key(name):
                key, leaf = name.rsplit('/', 1)
                pair = pending.setdefault(key, {})
                pair[leaf] = json.loads(raw)
                if len(pair) == 2:
                    check = upright_capsule_audit if key.startswith('capture/capsules-quality-final-') else audit
                    assert check(pair['report.json'], pair['scene.json'])['safety_passed'], key
                    audited += 1
                    if audited % 20 == 0:
                        print(f'Fresh safety audits: {audited}/77', flush=True)
                    del pending[key]
    assert seen == set(expected) and not pending
    analysis = json.loads((HERE / 'analysis.json').read_text(encoding='utf-8'))
    images = check_proofs(proofs, analysis)
    audited += verify_population_controls(images, audit if args.audit else None)
    if args.audit:
        assert audited == 77
    print(f'Verified {len(seen)} payloads, final 18/27 and 3/4 per OS, 10 CTests +25 Python tests per OS; fresh audits={audited}.')


if __name__ == '__main__':
    main()
