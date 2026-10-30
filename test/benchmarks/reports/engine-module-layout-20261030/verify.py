"""Verify the bounded relocation evidence; the inherited guard failure is explicit."""
import argparse
import hashlib
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    report = Path(__file__).resolve().parent
    root = report.parents[3]
    with tarfile.open(report / 'evidence.tar.xz') as archive:
        names = archive.getnames()

        def data(name):
            return archive.extractfile(name).read()

        def read(name):
            return json.loads(data(name))

        manifest = json.loads((report / 'contents.json').read_text(encoding='utf-8'))
        assert set(names) == set(manifest) and len(names) == len(manifest)
        for name, expected in manifest.items():
            content = data(name)
            assert len(content) == expected['bytes'] and hashlib.sha256(content).hexdigest() == expected['sha256'], name

        inputs = read('qualified-inputs.json')
        assert 'docs/edgn/steering.txt' not in inputs
        relocation = read('relocation.json')
        assert relocation['moved'] == 1831
        assert relocation['unchanged_production_c_cpp'] == 1317
        before = read('before-source.json')
        unchanged = [old for old in before if old.startswith(('native/src/', 'native/include/', 'native/internal/'))
                     and Path(old).suffix in {'.cpp', '.c', '.h', '.hpp'}]
        assert len(unchanged) == 1317
        for old in unchanged:
            # Both digests use LF; the original inventory's byte size used disk CRLF.
            assert before[old]['sha256'] == inputs[old.replace('native/', 'modules/rgn-engine/', 1)]['sha256']
        assert len(relocation['include_only_tests']) == 14
        for new in relocation['include_only_tests']:
            old = new.replace('modules/rgn-engine/', 'native/', 1)
            previous = data('inputs-before/' + old).replace(b'\r\n', b'\n')
            current = data('inputs/' + new).replace(b'\r\n', b'\n')
            assert previous.replace(b'"../../tools/scene/obj_mesh.h"', b'"obj_mesh.h"') == current
        metadata = read('metadata-preservation.json')
        assert metadata['review_candidates'] == 1083 and metadata['ids_unchanged'] and metadata['decisions_unchanged']
        assert metadata['numeric_defaults'] == 164
        for host in ('windows', 'linux'):
            config = read(f'configure-{host}/preservation.json')
            assert config['tools_before'] == config['tools_after'] and config['recipe_source_path_only']
            junit = [name for name in names if name.startswith(f'native-{host}/') and name.endswith('/tests.xml')]
            assert len(junit) == 1
            cases = ET.fromstring(data(junit[0])).findall('.//testcase')
            assert len(cases) == 13 and len({case.get('name') for case in cases}) == 13
            failed = [case.get('name') for case in cases if case.find('failure') is not None]
            assert failed == ['rgn.motion-control-packages']
            assert not any(case.find(tag) is not None for case in cases for tag in ('error', 'skipped'))
            native = read(junit[0].removesuffix('tests.xml') + 'regression.json')
            assert next(stage for stage in native['stages'] if stage['name'] == 'build')['passed']
            package = read(f'package-{host}/commands.json')
            assert len(package) == 5 and all(command['exit'] == 0 for command in package)
            assert read(f'smoke-{host}/result.json')['exit'] == 0
        python = read('python-summary.json')
        assert all(len(value['modules']) == 15 and value['selected'] == 157 for value in python.values())
        assert python['windows']['skipped'] == 4 and python['linux']['skipped'] == 0
        for value in python.values():
            for module, entry in value['modules'].items():
                receipt = read(entry['receipt'].replace('\\', '/'))
                assert next(stage for stage in receipt['stages'] if stage['name'] == module)['passed']
        assert read('inherited-motion-guard.json')['unchanged_controller_intent']
        assert len(read('inherited-motion-guard.json')['original_guard_failures']) == 1
        assert read('format-selection.json')['selected'] == 2094
        if args.check_source:
            for name, expected in inputs.items():
                content = (root / name).read_bytes().replace(b'\r\n', b'\n')
                assert hashlib.sha256(content).hexdigest() == expected['sha256'], name
            assert not (root / 'native').exists()
    print(f'Engine relocation: {len(inputs)} inputs; 12/13 native per OS; inherited guard refusal retained')


if __name__ == '__main__':
    main()
