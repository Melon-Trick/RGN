"""Verify the relocated Studio inputs and bounded consumer evidence."""
import argparse
import hashlib
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET


def sha(value):
    return hashlib.sha256(value).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    report = Path(__file__).resolve().parent
    index = json.loads((report / 'index-proof.json').read_text(encoding='utf-8'))
    storage = json.loads((report / 'storage.json').read_text(encoding='utf-8-sig'))
    assert index['inputs'] == 513 and index['all_qualified_inputs_match_index'] and index['all_463_modes_preserved']
    assert index['executable_modes'] == ['modules/rgn-studio/run.sh'] and index['protected_file_not_staged']
    assert storage['archive_verified_before_retirement'] and storage['headless50files_match_archive']
    assert len(storage['retired']) == 3 and all(entry['removed'] for entry in storage['retired'])
    with tarfile.open(report / 'evidence.tar.xz') as archive:
        manifest = json.loads((report / 'contents.json').read_text(encoding='utf-8'))
        assert set(archive.getnames()) == set(manifest) and len(archive.getnames()) == len(manifest)

        def data(name):
            return archive.extractfile(name).read()

        def read(name):
            return json.loads(data(name))

        for name, expected in manifest.items():
            value = data(name)
            assert len(value) == expected['bytes'] and sha(value) == expected['sha256'], name
        inputs = read('qualified-inputs.json')
        before = read('before-source.json')
        q = read('qualification.json')
        p = read('preservation.json')
        assert len(before) == q['moved'] == 463 and q['retired_source_root_absent']
        assert 'docs/edgn/steering.txt' not in inputs
        assert p['unchanged_owned_c_cpp'] == 319 and len(p['generated_comment_only']) == 15
        assert p['scene_helper_include_only'] == ['modules/rgn-studio/src/scene/scene_io.cpp']
        exceptions = set(p['generated_comment_only'] + p['scene_helper_include_only'])
        unchanged = vendor = authored = 0
        for old, previous in before.items():
            new = old.replace('tools/editor/', 'modules/rgn-studio/', 1)
            if '/vendor/' in old:
                assert previous['raw_sha256'] == inputs[new]['raw_sha256']
                vendor += 1
            elif Path(old).suffix in {'.c', '.cpp', '.h', '.hpp'} and new not in exceptions:
                assert previous['sha256'] == inputs[new]['sha256']
                unchanged += 1
            if old.startswith(('tools/editor/examples/', 'tools/editor/tests/fixtures/')):
                assert previous['sha256'] == inputs[new]['sha256']
                authored += 1
        assert (unchanged, vendor, authored) == (319, 25, 31)
        for new in exceptions:
            old = new.replace('modules/rgn-studio/', 'tools/editor/', 1)
            original = data('inputs-before/' + old).replace(b'\r\n', b'\n')
            current = data('inputs/' + new).replace(b'\r\n', b'\n')
            expected = original.replace(b'tools/editor/serialization/catalog.py', b'modules/rgn-studio/serialization/catalog.py') if new in p['generated_comment_only'] else original.replace(b'"../../../scene/obj_mesh.h"', b'"obj_mesh.h"')
            assert expected == current
        for name in ('run.ps1', 'run.sh'):
            assert before['tools/editor/' + name]['raw_sha256'] == inputs['modules/rgn-studio/' + name]['raw_sha256']
        catalog = data('inputs/modules/rgn-studio/serialization/keys.json').replace(b'\r\n', b'\n')
        assert sha(catalog.replace(b'modules/rgn-studio/', b'tools/editor/')) == before['tools/editor/serialization/keys.json']['sha256']
        assert p['review_candidates'] == 1083 and q['schema_and_numeric_baseline_identical']
        python = read('python-summary.json')
        common = {'rgn.editor-actor-codec', 'rgn.editor-scene-edit', 'rgn.editor-serialization-keys',
                  'rgn.editor-vendor', 'rgn.editor-boundaries', 'rgn.editor-boundaries-guard', 'rgn.editor-headless-launcher'}
        for host in ('windows', 'linux'):
            baseline = read(f'baseline-{host}/snapshot.json')
            configured = read(f'configure-{host}/snapshot.json')
            final = read(f'final-sdk-{host}.json')
            assert baseline['tools'] == configured['tools'] == final['tools']
            assert baseline['libraries'] == configured['libraries'] == final['libraries']
            assert configured['sdk_recipes_identical'] and configured['studio_recipes_normalized_identical'] and final['sdk_recipes_identical']
            assert data(f'baseline-{host}/sdk-recipes.txt') == data(f'configure-{host}/sdk-recipes.txt')
            names = [name for name in manifest if name.startswith(f'native-{host}/') and name.endswith('/tests.xml')]
            assert len(names) == 1
            cases = ET.fromstring(data(names[0])).findall('.//testcase')
            expected = common | ({'rgn.editor-input'} if host == 'windows' else set())
            assert len(cases) == len(expected) and {case.get('name') for case in cases} == expected
            assert not any(case.find(tag) is not None for case in cases for tag in ('failure', 'error', 'skipped'))
            receipt = read(names[0].removesuffix('tests.xml') + 'regression.json')
            assert receipt['passed']
            assert python[host]['selected'] == 48 and python[host]['skipped'] == 0 and len(python[host]['modules']) == 6
            assert all(module['passed'] for module in python[host]['modules'])
            summary = read(f'headless-{host}/summary.json')
            assert summary['passed'] and all(case['exit_code'] == case['expected'] for case in summary['cases'])
        launcher = read('launcher-windows/summary.json')
        assert len(launcher) == 3 and all(case['passed'] for case in launcher)
        assert {case['name'] for case in launcher} == {'build', 'skip build', 'missing build'}
        renders = read('render-checks.json')
        assert len(renders) == 4 and all(item['exit'] == 0 for item in renders[:2])
        for item in renders[2:]:
            assert item['pixels_identical'] and item['dimensions'] == [1600, 1000]
            assert sha((report / item['png']).read_bytes()) == item['png_sha256']
        assert b'ninja: no work to do.' in data('gradle-studio-windows.log')
        assert read('format-selection.json')['selected'] == 2094 and read('format-selection.json')['bash_powershell_identical']
        if args.check_source:
            root = report.parents[3]
            for name, expected in inputs.items():
                value = (root / name).read_bytes()
                assert sha(value.replace(b'\r\n', b'\n')) == expected['sha256'], name
                if '/vendor/' in name:
                    assert sha(value) == expected['raw_sha256'], name
            assert not (root / 'tools/editor').exists()
    print(f'Studio relocation: {len(inputs)} inputs; native8Windows/7Linux,48Python/OS,3launcher cases; SDK preserved')


if __name__ == '__main__':
    main()
