"""Verify retained, component-scoped evidence; never build or run navigation."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    report = Path(__file__).resolve().parent
    qualification = json.loads((report / 'qualification.json').read_text())
    archive = report / 'evidence.zip'
    assert digest(archive.read_bytes()) == qualification['archive_sha256']
    with zipfile.ZipFile(archive) as evidence:
        manifest = json.loads(evidence.read('MANIFEST.json'))
        assert set(evidence.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, entry in manifest.items():
            data = evidence.read(name)
            assert len(data) == entry['bytes'] and digest(data) == entry['sha256'], name

        def raw(name):
            return evidence.read('scratch/' + name)

        def obj(name):
            return json.loads(raw(name))

        def one(folder, leaf):
            matches = [n for n in manifest if n.startswith('scratch/' + folder + '/')
                       and n.endswith('/' + leaf)]
            assert len(matches) == 1, (folder, leaf)
            return evidence.read(matches[0])

        expected = {'rgn.controller-frontier', 'rgn.movement-controller',
                    'rgn.path-following', 'rgn.controller-lookahead',
                    'rgn.controller-lookahead.catmull', 'rgn.controller-lookahead.hermite',
                    'rgn.controller-lookahead.natural'}
        selections = {}
        for folder, count in [('final-windows', 3), ('families-windows', 4),
                              ('final-linux', 7), ('reviewed-windows', 1), ('review-linux', 1)]:
            record = json.loads(one(folder, 'regression.json'))
            xml = ET.fromstring(one(folder, 'tests.xml'))
            assert record['passed'] and record['tests'] == count
            assert int(xml.attrib['tests']) == count
            assert int(xml.attrib['failures']) == 0
            assert not xml.findall('.//failure') and not xml.findall('.//error')
            selections[folder] = set(record['selected_tests'])
            if 'rgn.movement-controller' in selections[folder]:
                assert b'braking_lattice_variants=216' in one(folder, 'tests.xml')
            if 'rgn.controller-frontier' in selections[folder]:
                assert b'ground_frontier_arrivals=24 braking_prefix_holds=0' in one(folder, 'tests.xml')
        assert selections['final-windows'] | selections['families-windows'] == expected
        assert selections['final-linux'] == expected
        assert selections['reviewed-windows'] == selections['review-linux'] == {'rgn.movement-controller'}
        review = obj('review-linux/result.json')
        assert len(review['runs']) == 11 and all(r['exit_code'] == 0 for r in review['runs'])
        assert b'braking_lattice_variants=216' in raw('review-linux/focused.stdout')
        memory = raw('review-linux/memory.stderr')
        assert b'1,514 allocs, 1,514 frees, 271,360 bytes allocated' in memory
        assert b'in use at exit: 0 bytes in 0 blocks' in memory
        assert b'ERROR SUMMARY: 0 errors' in memory
        assert b'13,670,831' in raw('review-linux/callgrind-annotate.stdout')
        assert b'Stop lattice failure:' in raw('focused-red.stderr')

        before = obj('recast-before-linux/result.json')['journeys']
        linux = obj('recast-linux/result.json')
        windows = obj('recast-windows/result.json')
        assert len(before) == 8 and sum(r['state'] == 5 for r in before) == 6
        assert linux['passed'] and windows['passed']
        assert linux['journeys'] == windows['journeys']
        assert len(linux['journeys']) == 8 and all(r['state'] == 5 for r in linux['journeys'])
        assert sorted(r['steps'] for r in linux['journeys']) == [832, 832, 838, 838, 5082, 5082, 5082, 5082]
        for phase in ['before', 'after']:
            with zipfile.ZipFile(io.BytesIO(raw(phase + '-linux/commands.zip'))) as commands:
                stream = commands.read('commands.bin')
            assert len(stream) == 1366896
            assert digest(stream) == '0f29d6ba167ff16769c36677f5309ca1304e1cadebf319dbe130cb1a26f1ced8'
            assert struct.unpack_from('II', stream) == (368, 760)
        assert obj('comparison.json')['complete_journeys'] == 64
        polish = obj('before-review-polish.json')
        assert linux['sdk_sha256'] == review['sdk_sha256'] == polish['linux_sdk_sha256']
        assert windows['sdk_sha256'] == polish['windows_sdk_sha256']

        benchmark = obj('benchmark/regression.json')
        assert benchmark['passed']
        assert set(benchmark['benchmarks']) == {'navigation-engine', 'avoidance'}
        for name, comparison in benchmark['benchmarks'].items():
            assert comparison['timing']['passed']
            assert comparison['timing']['reference_control']['passed']
            assert comparison['timing']['distributions']['candidate']['count'] == 8
            assert benchmark['object_controls'][name]['reference_sha256'] == benchmark['object_controls'][name]['candidate_sha256']
        unchanged = benchmark['binary_controls']['path-following']
        assert unchanged['identical'] and not unchanged['remeasured']
        assert unchanged['reference_sha256'] == unchanged['candidate_sha256']
        assert all(r['exit_code'] == 0 for r in obj('trace/result.json')['runs'])
        for name, count in [('reference', 32), ('candidate', 1997)]:
            rows = list(csv.DictReader(io.StringIO(raw('trace/' + name + '.csv').decode())))
            assert len(rows) == count
        assert digest((report / 'speeds.png').read_bytes()) == digest(raw('trace/speeds.png'))
        for source, sha in qualification['source_sha256'].items():
            archived = evidence.read('sources/after/' + source)
            assert digest(archived) == sha
            if check_source:
                root = report.parents[3]
                current = (root / source).read_text(encoding='utf-8').encode('utf-8')
                assert digest(current) == sha, source
    print('PASS: scoped evidence, 216 variants, 24 Ground / 8 Recast arrivals; no global closure.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
