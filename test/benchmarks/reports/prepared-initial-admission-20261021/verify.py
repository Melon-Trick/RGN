"""Verify retained admission evidence; --current additionally checks owned sources."""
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
    require(digest((folder/'initial-admission.png').read_bytes()) == manifest['visual_sha256'], 'visual hash')
    if args.current:
        for path, sha in manifest['source_text_sha256'].items():
            require(digest((root/path).read_text(encoding='utf-8').encode()) == sha, 'changed source: '+path)
    with zipfile.ZipFile(folder/'evidence.zip') as archive:
        require(set(archive.namelist()) == set(manifest['entries']), 'entry inventory')
        for name, sha in manifest['entries'].items():
            require(digest(archive.read(name)) == sha, 'entry hash: '+name)
        names = archive.namelist()

        def one(suffix):
            matches = [name for name in names if name.endswith(suffix)]
            require(len(matches) == 1, 'ambiguous/missing '+suffix)
            return matches[0]

        def data(suffix):
            return json.loads(archive.read(one(suffix)))

        def junit(suffix, total, failed):
            cases = ET.fromstring(archive.read(one(suffix))).findall('.//testcase')
            require(len(cases) == total, 'test count: '+suffix)
            failures = {c.get('name') for c in cases if c.find('failure') is not None or c.find('error') is not None}
            require(failures == set(failed), 'failure set: '+suffix)
            require(not any(c.find('skipped') is not None for c in cases), 'skipped: '+suffix)

        junit('varied-final-windows/20261021-193728-dca0b717/tests.xml', 2, [])
        junit('windows/development/20261021-194853-22bb9315/tests.xml', 43,
              ['rgn.ground-corpus.undulating-links', 'rgn.editor-crowd-smoothing-2'])
        junit('development/20261021-194902-6e39aea7/tests.xml', 43, [])
        require(data('development/20261021-194902-6e39aea7/regression.json')['passed'], 'Linux graph')
        require(data('bindings-windows/20261021-201607-882b5c67/regression.json')['passed'], 'Windows FFM/publication')
        controls = data('reference-clients.json')
        require(controls['complete_frozen_sdk'] and not controls['native_object_substitution'], 'whole reference SDK')
        require([r['exit_code'] for r in controls['stages'] if r['name'].startswith('red-')] == [1, 1], 'native/C red')
        red = archive.read(one('java-reference-sdk-valid.log')).decode(errors='replace')
        require('Java admits a certified correction of an unchanged request' in red, 'Java red assertion')
        require(data('java-reference-sdk-valid.json')['exit_code'] == 1, 'Java reference rejection')
        review = data('rgn-initial-admission-review-8k4eyedg/qualification.json')
        require(review['strict_tidy_passed'] and len(review['stages']) == 30
                and all(row['exit_code'] == 0 for row in review['stages']), 'paired strict review')
        require(review['unchanged_legacy']['cognition'] == {'reference': 47, 'candidate': 47}, 'legacy finding')
        require(data('rgn-initial-admission-memory-qssd43w1/qualification.json')['passed'], 'Memcheck')
        reference, candidate = data('witness-reference.json'), data('witness-candidate.json')
        require((reference['status'], candidate['status']) == (4, 1), 'witness statuses')
        for row in (reference, candidate):
            require(row['preparation_status'] == 1, 'private preparation')
            require(row['input_preference_at_admission'] == row['requested_velocity'], 'witness read-set')
            require(row['fixed_before'] == row['fixed_after'], 'fixed-body state')
        controls = data('timeout-controls/regression.json')
        require(len(controls['stages']) == 6 and controls['passed'], 'isolated Windows controls')
        observations = data('timeout-controls/observations.json')
        require(observations['passed'] and len(observations['rows']) == 36
                and observations['ground_observations_byte_identical'], 'historical observations')
        require(all(r['non_cpu_sha256'][0] == r['non_cpu_sha256'][1]
                    and r['progress']['passed'] for r in observations['rows']), 'smoothing observations')
        benches = [n for n in names if n.startswith('rgn-initial-admission-benchmarks-') and n.endswith('/regression.json')]
        require(len(benches) == 1, 'benchmark campaign')
        bench = json.loads(archive.read(benches[0]))
        require(bench['passed'] and len(bench['rows']) == 21, '21 historical benchmarks')
        print('Admission evidence verified; Windows initial timeouts retained; current sources='+str(args.current))


if __name__ == '__main__':
    main()
