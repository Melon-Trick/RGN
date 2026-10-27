"""Check retained evidence for the shared-quota scheduling fix, without rerunning it."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    root = Path(__file__).resolve().parent
    q = json.loads((root / 'qualification.json').read_text())
    assert sha((root / 'evidence.zip').read_bytes()) == q['archive_sha256']
    with zipfile.ZipFile(root / 'evidence.zip') as archive:
        manifest = json.loads(archive.read('MANIFEST.json'))
        assert set(archive.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, item in manifest.items():
            data = archive.read(name)
            assert len(data) == item['bytes'] and sha(data) == item['sha256'], name

        def raw(name):
            return archive.read('scratch/' + name)

        def obj(name):
            return json.loads(raw(name))

        def one(folder, leaf):
            names = [n for n in manifest if n.startswith('scratch/' + folder + '/')
                     and n.endswith('/' + leaf)]
            assert len(names) == 1, names
            return archive.read(names[0])

        for folder, count in [('functional-windows', 7), ('functional-linux/development', 7),
                              ('functional-final-windows', 1),
                              ('functional-final-linux/development', 1)]:
            record = json.loads(one(folder, 'regression.json'))
            tests = ET.fromstring(one(folder, 'tests.xml'))
            assert record['passed'] and len(record['selected_tests']) == count
            assert int(tests.attrib['tests']) == count and int(tests.attrib['failures']) == 0
            text = ET.tostring(tests).decode()
            assert 'directed_cost_oracle_comparisons=576' in text
            assert 'feasible_first_chains=108 successful=108' in text
            assert 'short_quota_refusals=108 reverse_no_path=108' in text
            for case in tests.iter('testcase'):
                if case.get('name') == 'rgn.ground-corpus.undulating-links':
                    assert float(case.get('time')) < 600
        red = json.loads(one('functional-red', 'regression.json'))
        assert not red['passed'] and red['selected_tests'] == ['rgn.multi-domain-cost']
        assert b'feasible-first chain lost within total quota' in one('functional-red', 'tests.xml')
        final = obj('functional-final-linux/result.json')
        assert all(v['exit_code'] == 0 for v in final['runs']) and final['sdk_identical']
        assert final['sdk_before_sha256'] == final['sdk_after_sha256']
        first = obj('functional-linux/result.json')['runs']
        assert all(v['exit_code'] == 0 for v in first[:-1])
        assert first[-1]['name'] == 'fixture-cognitive' and first[-1]['exit_code'] == 1
        assert b'complexity of 47 (threshold 25)' in raw('functional-memory/original-fixture-cognitive.stdout')
        expected = {'rgn.ground-corpus.dungeon': (30, 2),
                    'rgn.ground-corpus.undulating-walk': (14, 18),
                    'rgn.ground-corpus.undulating-links': (16, 16)}
        for platform in ['windows', 'linux']:
            log = raw('functional-' + platform + '-complete.log').decode()
            parts = re.split(r'\n\d+/\d+ Testing: ([^\r\n]+)\r?\n', log)
            outputs = dict(zip(parts[1::2], parts[2::2]))
            for name, counts in expected.items():
                v = obj('functional-' + platform + '-consumption.json')[name]
                assert (v['accepted'], v['initial_refused']) == counts
                assert v['passed'] and v['unsupported'] == 0
                output = outputs[name]
                assert output.count('reservation_gate=accepted ') == counts[0]
                assert output.count('reservation_gate=baseline_motion_refused') == counts[1]
                assert output.count('reservation_gate=') == 32 and 'Test Passed.' in output
            objects = obj('functional-' + platform + '-objects.json')
            assert objects['before_count'] == objects['after_count'] == 429
            assert len(objects['changed']) == 1 and 'bidirectional_route_search.cpp' in objects['changed'][0]
            assert not objects['added'] and not objects['removed']
        runs = obj('functional-memory/result.json')['runs']
        assert runs[0]['exit_code'] == 1 and all(v['exit_code'] == 0 for v in runs[1:])
        mem = raw('functional-memory/memcheck.stderr')
        assert b'ERROR SUMMARY: 0 errors' in mem and b'in use at exit: 0 bytes' in mem
        assert b'114,584 allocs, 114,584 frees, 50,013,437 bytes allocated' in mem
        assert b'146,312,801 (100.0%)  PROGRAM TOTALS' in raw('functional-memory/annotate.stdout')
        hot = obj('functional-hot/regression.json')
        assert hot['passed'] and set(hot['benchmarks']) == {'route-attempt'}
        timing = hot['benchmarks']['route-attempt']['timing']
        assert timing['passed'] and timing['reference_control']['passed']
        assert all(timing['distributions'][v]['count'] == 8
                   for v in ['reference', 'candidate', 'reference_control'])
        for name, code in [('before', 1), ('real-cost', 1), ('pure-dijkstra', 1),
                           ('feasible-first-geometric', 0)]:
            assert obj(name + '-result.json')['runs'][-1]['exit_code'] == code
        for name, digest in q['source_sha256'].items():
            assert sha(archive.read('after/' + name).replace(b'\r\n', b'\n')) == digest
            if check_source:
                assert sha((root.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == digest, name
    print('route-feasible-first: targeted evidence verified; physical initial refusals remain open')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
