"""Verify the retained scope of the native guidance-support extraction."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile

def digest(value):
    return hashlib.sha256(value).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current', action='store_true')
    args = parser.parse_args()
    base = Path(__file__).resolve().parent
    root = base.parents[3]
    proof = json.loads((base/'qualification.json').read_text())
    assert proof['passed'] and not proof['remaining_closed']
    assert proof['parent'] == 'e3c711239e13df3f086b38a8ff200af93c8050e5'
    assert digest((base/'evidence.zip').read_bytes()) == proof['archive_sha256']
    assert digest((base/'support-history.png').read_bytes()) == proof['visual_sha256']
    with zipfile.ZipFile(base/'evidence.zip') as archive:
        def read(name):
            return json.loads(archive.read(name))
        assert set(archive.namelist()) == set(proof['entries'])
        assert not any('docs/edgn/steering.txt' in name for name in archive.namelist())
        for name, sha in proof['entries'].items():
            assert digest(archive.read(name)) == sha, name
        for name in ['README.md', 'verify.py']:
            assert archive.read('report/'+name) == (base/name).read_bytes()
        for name, sha in proof['source_files'].items():
            assert digest(archive.read('frozen/'+name).replace(b'\r\n', b'\n')) == sha, name
            if args.current:
                assert digest((root/name).read_bytes().replace(b'\r\n', b'\n')) == sha, name
        mechanical = read('mechanical/qualification.json')
        assert mechanical['passed'] and mechanical['reference'] == proof['parent']
        assert len(mechanical['rows']) == 2
        for row in mechanical['rows']:
            suffix = Path(row['source']).suffix[1:]
            assert row['exact_formatted_move']
            assert digest(archive.read('mechanical/reference.'+suffix)) == row['reference_sha256']
            expected = archive.read('mechanical/expected.'+suffix)
            assert digest(expected) == row['expected_sha256'] == row['normalized_current_sha256']
            assert expected == archive.read('frozen/'+row['source']).replace(b'\r\n', b'\n')
        required = {'rgn.editor-stationary-guidance', 'rgn.ground-motion-corpus',
                    'rgn.reservation-batch', 'rgn.movement-preparation',
                    'rgn.editor-reserved-execution', 'rgn.editor-intent-step',
                    'rgn.editor-intent-step-stopping', 'rgn.editor-boundaries'}
        for platform in ['windows', 'linux']:
            prefix = 'validation/'+platform+'/'
            result = read(prefix+'regression.json')
            assert result['passed'] and result['tests'] == 37
            assert all(stage['passed'] for stage in result['stages'])
            tests = ET.fromstring(archive.read(prefix+'tests.xml'))
            assert int(tests.get('tests')) == 37
            assert all(int(tests.get(key, 0)) == 0 for key in ['failures', 'errors', 'skipped', 'disabled'])
            cases = {case.get('name'): case for case in tests.findall('testcase')}
            assert set(cases) == set(result['selected_tests']) and required <= set(cases)
            assert all(case.find('failure') is None and case.get('status') == 'run' for case in cases.values())
            java = archive.read(prefix+'java.log')
            assert b'RGN Java binding test suite passed' in java and b'BUILD SUCCESSFUL' in java
            assert b':verifyPublication' in java
        review = read('review/qualification.json')
        assert review['passed'] and len(review['sources']) == 3
        assert len(review['stages']) == 6 and all(row['exit'] == 0 for row in review['stages'])
        for name, sha in review['sources'].items():
            assert digest(archive.read('frozen/'+name)) == sha, name
        formatting = read('format.json')
        assert formatting['passed'] and len(formatting['sources']) == 4
        for name, sha in formatting['sources'].items():
            assert digest(archive.read('frozen/'+name).replace(b'\r\n', b'\n')) == sha
        boundaries = read('boundaries/qualification.json')
        assert boundaries['passed'] and boundaries['no_native_studio_dependency']
        assert boundaries['old_support_implementation_removed']
        assert all(stage['exit'] == 0 for stage in boundaries['stages'])
        assert set(boundaries['archives']) == {'native', 'studio'}
        for name, row in boundaries['archives'].items():
            assert row['support_object_in_native_only'] and row['old_object_absent']
            members = archive.read('boundaries/'+name+'-members.log').decode().splitlines()
            assert 'guidance_support.cpp.o' not in members
            assert members.count('preparation_support.cpp.o') == (1 if name == 'native' else 0)
        post = read('post/qualification.json')
        assert post['passed'] and len(post['history']) == 3
        assert all(row['non_cpu_facts_identical'] for row in post['history'])
        assert boundaries['archives']['native']['sha256'] == post['native_archive_sha256']
        stages = {s['name']: s for s in post['stages']}
        assert len(stages) == 10
        cpu_names = {'build_ms', 'build_phases_ms', 'calculation_ms', 'ground_stages_ns',
                     'last_audit_ms', 'last_check_ms', 'last_step_ms', 'query_ms', 'recovery_ms'}
        assert set(post['excluded_cpu_names']) == cpu_names
        for row in post['history']:
            before = read('post/'+row['name']+'/reference.json')
            after = read('post/'+row['name']+'/candidate.json')
            def facts(v):
                if isinstance(v, dict):
                    return {k: facts(x) for k, x in v.items() if k not in cpu_names}
                if isinstance(v, list):
                    return [facts(x) for x in v]
                return v
            assert facts(before) == facts(after)
            assert before['navigation'] == after['navigation'] == 'failed'
            assert stages[row['name']+'-reference']['exit'] == stages[row['name']+'-candidate']['exit'] == 1
            geometry = read('post/'+row['name']+'/geometry.json')
            assert geometry['steps'] == 0 and geometry['scene'] == after['scene']
            assert geometry['source_geometry'] and stages[row['name']+'-geometry']['exit'] == 3
        assert post['memcheck_version'] == 'valgrind-3.27.1'
        log = archive.read('post/memcheck.log')
        assert b'ERROR SUMMARY: 0 errors' in log
        assert b'All heap blocks were freed -- no leaks are possible' in log
        assert stages['memcheck']['exit'] == 0
        benchmarks = read('benchmarks/qualification.json')
        assert benchmarks['passed'] and len(benchmarks['rows']) == 21
        assert benchmarks['native_archive_sha256'] == post['native_archive_sha256']
        assert all(row['identical_to_qualified_reference_and_candidate']
                   and row['inherited_original_absolute_contract'] for row in benchmarks['rows'])
        original = read('benchmarks-original.json')
        assert original['passed'] and len(original['rows']) == 21 and not original['failures']
        assert {row['name'] for row in benchmarks['rows']} == {row['name'] for row in original['rows']}
        for row in benchmarks['rows']:
            old = next(v for v in original['rows'] if v['name'] == row['name'])
            assert row['sha256'] == old['linked']['reference']['sha256'] == old['linked']['candidate']['sha256']
            assert all(next(s for s in original['stages'] if s['name'] == 'absolute-'+row['name']+'-'+role)['passed']
                       for role in ['reference', 'candidate'])
        if args.current:
            assert digest((root/'build/Linux/editor-headless/native/librgn_native.a').read_bytes()) == post['native_archive_sha256']
            for name in proof['removed_files']:
                assert not (root/name).exists(), name
    print('Native guidance support: mechanical move, 37 contracts per OS, FFM/publication, review, historical facts and memory verified; no Ground closure')

if __name__ == '__main__':
    main()
