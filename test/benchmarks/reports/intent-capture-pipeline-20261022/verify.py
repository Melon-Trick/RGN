"""Verify the retained capture pipeline scope; --current also checks source text."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def require(condition, message):
    if not condition:
        raise ValueError(message)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    root = folder.parents[3]
    manifest = json.loads((folder/'manifest.json').read_text(encoding='utf-8'))
    digest = lambda raw: hashlib.sha256(raw).hexdigest()
    require(digest((folder/'evidence.zip').read_bytes()) == manifest['evidence_zip_sha256'], 'archive hash')
    if args.current:
        for name, expected in manifest['source_text_sha256'].items():
            require(digest((root/name).read_text(encoding='utf-8').encode()) == expected, 'changed source: '+name)
    with zipfile.ZipFile(folder/'evidence.zip') as archive:
        require(len(archive.namelist()) == len(set(archive.namelist())), 'duplicate entries')
        require(set(archive.namelist()) == set(manifest['entries']), 'inventory')
        for name, expected in manifest['entries'].items():
            require(digest(archive.read(name)) == expected, 'entry: '+name)
        read = lambda name: json.loads(archive.read(name))
        audit = read('audit.json')
        require(audit['passed'] and len(audit['hosts']) == 2, 'host qualification')
        for row in audit['hosts']:
            report = read(row['path'])
            require(report['passed'] and report['tests'] == 26, 'native scope')
            require(all(s['exit_code'] == 0 for s in report['stages']), 'host stage failure')
            cases = ET.fromstring(archive.read(row['path'].replace('regression.json', 'tests.xml'))).findall('.//testcase')
            require(len(cases) == 26 and not any(c.find(t) is not None for c in cases for t in ['failure', 'error', 'skipped']), 'JUnit')
            java = next(s for s in report['stages'] if s['name'] == 'java')
            require(all(task in java['command'] for task in ['check', 'nativeTest', 'build', 'verifyPublication']), 'Java graph')
        review = read(audit['review'])
        require(review['passed'] and review['candidate_strict_tidy_passed'] and len(review['stages']) == 6, 'review')
        require(all(s['exit_code'] == 0 for s in review['stages']), 'review stage failure')
        values = {r['function']: r['value'] for r in review['pipeline_functions']}
        require(review['capture_before'] == 47 and values == {
            'workerSourcesCapable': 7, 'captureSources': 19, 'captureControllerCommands': 8,
            'captureIntentPreparation': 12}, 'cognition')
        memory = read(audit['memory'])
        require(memory['passed'] and len(memory['stages']) == 2, 'memory scope')
        for stage in memory['stages']:
            text = archive.read(audit['memory'].replace('qualification.json', stage['name']+'.log')).decode()
            require(stage['exit_code'] == 0 and 'ERROR SUMMARY: 0 errors' in text and
                    'All heap blocks were freed' in text, 'memory retirement')
        reference = read(audit['reference_memory'])
        require(reference['passed'] and not reference['native_object_substitution'] and reference['client_stdout_identical'], 'complete reference SDK client')
        require(reference['heap_usage'] == reference['candidate_heap_usage'] == ['6,646', '6,646', '2,446,128'], 'allocation comparison')
        benchmarks = read(audit['benchmarks'])
        require(benchmarks['passed'] and len(benchmarks['rows']) == 21 and not benchmarks['failures'], 'historical benchmarks')
        history = read('historical-comparison.json')
        require(history['passed'] and len(history['rows']) == 64 and all(r['equal'] and r['scene_equal'] for r in history['rows']), 'historical report comparison')
        require(len(audit['core']) == 2, 'short-scope platforms')
        for path in audit['core']:
            report = read(path)
            require(report['passed'] and report['scope'] == 'intent-preparation-core' and report['tests'] == 8, 'short scope')
            require(not any(s['name'] == 'java' for s in report['stages']), 'no repeated Gradle graph')
        for host in ['windows', 'linux']:
            text = archive.read('scopes-'+host+'.log').decode(errors='replace')
            require('Ran 9 tests' in text and '\nOK' in text.replace('\r\n', '\n'), 'scope composition tests')
    print('Capture pipeline verified: 26 contracts and FFM/publication per OS; short scope 8/8; nine Ground failures remain open')


if __name__ == '__main__':
    main()
