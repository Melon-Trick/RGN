"""Verify synchronous Navigator settings borrowing and preserved public ownership."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def tokens(data):
    pieces = re.findall(r'"(?:\\.|[^"\\])*"|//[^\n]*|/\*.*?\*/|\S', data.decode(), re.DOTALL)
    return [p for p in pieces if not p.startswith('//') and not p.startswith('/*')]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    q = json.loads((folder / 'qualification.json').read_text())
    assert q['passed'] and len(q['categories']) == 5
    archive = folder / 'evidence.zip'
    assert digest(archive.read_bytes()) == q['evidence_sha256']
    with zipfile.ZipFile(archive) as z:
        manifest = json.loads(z.read('manifest.json'))
        assert set(z.namelist()) == set(manifest) | {'manifest.json'}
        for name, row in manifest.items():
            data = z.read(name)
            assert digest(data) == row['sha256'] and len(data) == row['bytes'], name
        for source in q['sources'][:3]:
            before = z.read('sources/before/' + source)
            after = z.read('sources/after/' + source)
            if source.endswith('navigation_navigator.cpp'):
                head, sep, tail = before.partition(b'NavigationNavigator::NavigationNavigator(')
                assert sep and head.count(b'MovementControllerSettings controllerSettings,') == 1
                before = head.replace(b'MovementControllerSettings controllerSettings,', b'const MovementControllerSettings& controllerSettings,') + sep + tail
            else:
                before = before.replace(b'MovementControllerSettings controllerSettings,', b'const MovementControllerSettings& controllerSettings,')
            before = before.replace(b'std::move(controllerSettings)', b'controllerSettings')
            assert tokens(before) == tokens(after), source
        facade = z.read('sources/after/native/src/engine/agents/navigation_navigator.cpp')
        assert facade.count(b'NOLINTNEXTLINE(performance-unnecessary-value-param)') == 1
        assert b'public by-value ABI' in facade
        test = q['sources'][3]
        old_test = z.read('sources/before/' + test)
        new_test = z.read('sources/after/' + test)
        start = new_test.index(b'bool settingsAreRetained(')
        end = new_test.index(b'} // namespace', start)
        helper = new_test[start:end]
        assert b'strategy.reset();' in helper and b'retained.reset();' in helper
        assert b'lifetime.expired()' in helper and b'NavigationNavigator moved(std::move(original))' in helper
        restored = new_test[:start] + new_test[end:]
        restored = restored.replace(b'    ok &= settingsAreRetained(registry, scheduler);\n', b'')
        strip = lambda x: re.sub(rb'^#include[^\n]*\n', b'', x, flags=re.MULTILINE)
        assert tokens(strip(restored)) == tokens(strip(old_test))
        before = json.loads(z.read('runs/before-review/receipt.json'))
        final = json.loads(z.read('runs/final-review/receipt.json'))
        assert [row['exit'] for row in before] == [1, 0]
        assert [row['exit'] for row in final] == [0, 0]
        assert len(re.findall(rb'^.+?:\d+:\d+: error:', z.read('runs/before-review/0.log'), re.MULTILINE)) == 2
        assert json.loads(z.read('runs/query-pipeline-review.json'))['exit'] == 0
        assert json.loads(z.read('runs/test-review/qualification.json'))['exit'] == 0
        assert len(q['feedback']) == 4
        for path, count in q['feedback'].items():
            data = json.loads(z.read(path))
            assert data['passed'] and data['tests'] == count == 9
        for system in ['windows', 'linux']:
            assert z.read('runs/before-production-' + system + '/headers.json') == z.read('runs/after-production-' + system + '/headers.json')
            assert len(json.loads(z.read('runs/before-production-' + system + '/headers.json'))) == 193
            a = json.loads(z.read('runs/before-production-' + system + '/public-constructor-symbols.json'))
            b = json.loads(z.read('runs/after-production-' + system + '/public-constructor-symbols.json'))
            assert a == b and len(a) == 2
            private = json.loads(z.read('runs/private-abi-' + system + '.json'))
            assert 'MovementControllerSettings const&' not in private[0]['private_constructor']
            assert 'MovementControllerSettings const&' in private[1]['private_constructor']
            assert z.read('runs/before-probe-' + system + '/run.log') == z.read('runs/after-probe-' + system + '/run.log')
            for role in ['before', 'after']:
                probe = json.loads(z.read('runs/' + role + '-probe-' + system + '/qualification.json'))
                assert probe['passed'] and probe['cases'] == 36 and probe['exit'] == 0
                regression = json.loads(z.read('runs/' + role + '-regression-' + system + '/qualification.json'))
                assert regression['passed'] and regression['exit'] == 0
        for role in ['before', 'after']:
            memory = json.loads(z.read('runs/' + role + '-memory/qualification.json'))
            assert memory['passed'] and len(memory['rows']) == 4
            for row in memory['rows']:
                assert row['exit'] == 0
                ending = 'memcheck' if row['mode'] == 'memcheck' else 'asan'
                log = z.read('runs/' + role + '-memory/' + row['name'] + '-' + ending + '.log')
                if ending == 'memcheck':
                    assert b'0 errors from 0 contexts' in log and b'in use at exit: 0 bytes in 0 blocks' in log
                else:
                    assert b'ERROR: AddressSanitizer' not in log and b'runtime error:' not in log
            objects = json.loads(z.read('runs/' + role + '-memory/instrumented-objects.json'))
            assert len(objects) == 2
            for obj in objects:
                data = z.read('runs/' + role + '-memory/' + obj['object'])
                assert digest(data) == obj['sha256']
                assert b'__asan_' in data and b'__ubsan_' in data
        if args.check_source:
            root = folder.parents[3]
            for source in q['sources']:
                assert (root / source).read_bytes().replace(b'\r\n', b'\n') == z.read('sources/after/' + source)
    print('Verified five categories:private borrow/owned settings;strict owners/test;public ABI;36 contracts+144 cases;8 memory processes.')


if __name__ == '__main__':
    main()
