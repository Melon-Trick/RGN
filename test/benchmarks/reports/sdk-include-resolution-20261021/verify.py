"""Verify scoped include-resolution evidence and unchanged classifications."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    root = folder.parents[3]
    digest = lambda value: hashlib.sha256(value).hexdigest()
    meta = json.loads((folder/'qualification.json').read_text())
    assert digest((folder/'evidence.zip').read_bytes()) == meta['archive_sha256']
    with zipfile.ZipFile(folder/'evidence.zip') as archive:
        assert len(archive.namelist()) == len(set(archive.namelist()))
        assert set(archive.namelist()) == set(meta['entries'])
        for name, expected in meta['entries'].items():
            assert digest(archive.read(name)) == expected, name
        read = lambda name: archive.read(name).decode('utf-8')
        load = lambda name: json.loads(read(name))
        corpus = archive.read('corpus.json')
        assert len(json.loads(corpus)) == 9894
        results = {}
        for host in ['windows','linux']:
            red = read('red-'+host+'.log')
            assert 'FAILED (failures=1' in red
            assert 'test_system_include_does_not_canonicalize_unrelated_module_roots' in red
            tools = load(host+'/regression.json')
            assert tools['passed'] and all(stage['passed'] for stage in tools['stages'])
            output = read(host+'/python.log')
            assert 'Ran 190 tests' in output and 'OK (skipped=3)' in output
            owners = load('ownership-'+host+'/receipt.json')
            assert owners['exit_code'] == 0 and len(owners['cases']) == len(set(owners['cases'])) == 48
            native = load('native-'+host+'/regression.json')
            assert native['passed'] and native['tests'] == 2 and all(stage['passed'] for stage in native['stages'])
            junit = ET.fromstring(archive.read('native-'+host+'/tests.xml'))
            assert len(junit.findall('.//testcase')) == 2
            assert not junit.findall('.//failure') and not junit.findall('.//error') and not junit.findall('.//skipped')
            for phase, paths in [('reference',26697),('candidate',12993)]:
                prefix = host+'-'+phase+'/'
                receipt = load(prefix+'receipt.json')
                assert receipt['exit_code'] == 0 and receipt['rows'] == 9894
                assert receipt['corpus_sha256'] == digest(corpus)
                resolver = 'sources/reference.cmake' if phase == 'reference' else 'candidate/native/cmake/include_resolution.cmake'
                assert receipt['resolver_sha256'] == digest(archive.read(resolver))
                assert digest(archive.read(prefix+'results.txt')) == receipt['result_sha256']
                events = [json.loads(line) for line in read(prefix+'file-events.jsonl').splitlines()]
                counts = Counter(row['args'][0] for row in events)
                assert dict(counts) == receipt['calls']
                assert counts == {'REAL_PATH':paths,'RELATIVE_PATH':7667,'GLOB_RECURSE':1}
                results[host,phase] = read(prefix+'results.txt').splitlines()
            assert results[host,'reference'] == results[host,'candidate']
        assert results['windows','candidate'] == results['linux','candidate']
        assert set(load('ownership-windows/receipt.json')['cases']) == set(load('ownership-linux/receipt.json')['cases'])
    if args.current:
        assert meta['source_hash_mode'] == 'LF-normalized text; archived entries retain their exact bytes'
        for name, expected in meta['sources'].items():
            assert digest((root/name).read_bytes().replace(b'\r\n',b'\n')) == expected, name
    print('Five scoped categories pass; 9894 classifications unchanged per platform.')


if __name__ == '__main__':
    main()
