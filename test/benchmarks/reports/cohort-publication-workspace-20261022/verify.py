"""Verify shared cohort publication evidence; --current also checks source text."""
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
    require(digest((folder/'evidence.zip').read_bytes()) == manifest['evidence_zip_sha256'], 'archive')
    require(digest((folder/'playback.png').read_bytes()) == manifest['visual_sha256'], 'visual')
    if args.current:
        for name, sha in manifest['source_text_sha256'].items():
            require(digest((root/name).read_text(encoding='utf-8').encode()) == sha, 'changed source: '+name)
    with zipfile.ZipFile(folder/'evidence.zip') as archive:
        require(len(archive.namelist()) == len(set(archive.namelist())), 'duplicate entries')
        require(set(archive.namelist()) == set(manifest['entries']), 'inventory')
        for name, sha in manifest['entries'].items():
            require(digest(archive.read(name)) == sha, 'entry: '+name)
        read = lambda name: json.loads(archive.read(name))
        audit = read('audit.json')
        require(audit['passed'], 'scope audit')
        for group, counts in [('qualified', [14, 13]), ('final', [6, 5])]:
            require(len(audit[group]) == 2, group+' platforms')
            for path, count in zip(audit[group], counts):
                report = read(path)
                require(report['passed'] and report['tests'] == count, 'host scope')
                require(all(s['exit_code'] == 0 for s in report['stages']), 'host stages')
                cases = ET.fromstring(archive.read(path.replace('regression.json', 'tests.xml'))).findall('.//testcase')
                require(len(cases) == count and not any(c.find(t) is not None for c in cases for t in ['failure', 'error', 'skipped']), 'JUnit')
                if group == 'qualified':
                    java = next(s for s in report['stages'] if s['name'] == 'java')
                    require(all(t in java['command'] for t in ['check', 'nativeTest', 'build', 'verifyPublication']), 'FFM/publication')
                else:
                    require(any('cohort_frozen_grant_variants=9' in (c.findtext('system-out') or '') for c in cases), 'permanent variants')
        for name, count in [(audit['review'], 9), (audit['grant_review'], 2)]:
            review = read(name)
            require(review['passed'] and len(review['stages']) == count and all(s['exit_code'] == 0 for s in review['stages']), 'review')
        require([s['exit_code'] for s in read('grant-red-normalized/receipt.json')['stages']] == [0, 0, 1], 'red control')
        require([s['exit_code'] for s in read('grant-green/receipt.json')['stages']] == [0, 0, 0], 'green control')
        memory = read(audit['memory'])
        require(memory['passed'] and not memory['runner_jolt_memory_qualified'], 'memory scope')
        text = archive.read(audit['memory'].replace('qualification.json', 'memcheck.log')).decode()
        require('ERROR SUMMARY: 0 errors' in text and 'All heap blocks were freed' in text and '30,776 allocs, 30,776 frees' in text, 'memory retirement')
        history = read(audit['history'])
        require(history['passed'] and len(history['rows']) == 9, 'historical scope')
        parent = audit['history'].rsplit('/', 1)[0]
        for row in history['rows']:
            before, after = [read(parent+'/'+row['name']+'/'+role+'.json') for role in ['reference', 'candidate']]
            require(before['scene'] == after['scene'] and read(parent+'/'+row['name']+'/differences.json') == [], 'historical facts')
        require(read('sdk-identity.json')['passed'] and read('sdk-identity.json')['linux_native_identical_to_21d26785'], 'native SDK')
        visual = read('visual.json')
        require(sum(r['arrivals'] for r in visual['rows']) == 4 and all(r['steps'] == 480 for r in visual['rows']), 'native playback')
    print('Shared publication verified: 14/13 contracts and FFM/publication, 6/5 final controls, nine grant variants and nine historical comparisons; Ground remains open')


if __name__ == '__main__':
    main()
