"""Check the dated graph-view extraction and its retained validation scopes."""
import hashlib
import json
from pathlib import Path
import re
from zipfile import ZipFile


def normalized(body):
    return re.sub(r'\s+', '', re.sub(r'//[^\n]*|/\*[\s\S]*?\*/', '', body))


def extraction_identity(before, after):
    expected = before[before.index('struct RouteState {'):before.rindex('\n} // namespace')]
    for old, new in [
        ('struct RouteState {', 'struct RouteStateKernel {'),
        ('explicit RouteState(', 'explicit RouteStateKernel('),
        ('std::shared_ptr<const RouteTopology> topology;', 'std::shared_ptr<const Graph> topology;'),
        ('return topology->distanceScale\n               * geometry_detail::distanceDouble(topology->snapshot.nodes[from].bounds.center(),\n                                                 topology->snapshot.nodes[to].bounds.center());',
         'return topology->heuristic(from, to);'),
        ('topology->snapshot.nodes[a].id < topology->snapshot.nodes[b].id',
         'topology->nodeId(a) < topology->nodeId(b)'),
        ('topology->outgoing()[node]', 'topology->outgoingEdges(node)'),
        ('topology->edges[index]', 'topology->edge(index)'),
        ('topology->incoming[node]', 'topology->incomingEdges(node)'),
    ]:
        assert old in expected, old
        expected = expected.replace(old, new)
    actual = after[after.index('struct RouteStateKernel {'):after.rindex('\n} // namespace')]
    assert normalized(expected) == normalized(actual)


folder = Path(__file__).resolve().parent
proof = json.loads((folder / 'qualification.json').read_text(encoding='utf-8'))
path = folder / proof['archive']['file']
assert path.stat().st_size == proof['archive']['bytes']
assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
with ZipFile(path) as archive:
    assert len(archive.namelist()) == len(proof['manifest'])
    assert set(archive.namelist()) == set(proof['manifest'])
    for name, row in proof['manifest'].items():
        data = archive.read(name)
        assert len(data) == row['bytes']
        assert hashlib.sha256(data).hexdigest() == row['sha256']

    def read(name):
        return json.loads(archive.read(name))

    extraction_identity(archive.read('reference/route_state.h').decode('utf-8'),
                        archive.read('sources/native/internal/rgn/planning/incremental/route_state_kernel.h')
                        .decode('utf-8').replace('\r\n', '\n'))
    selected = []
    for name in proof['consumer_reports']:
        report = read(name)
        assert report['passed'] and report['scope'] == 'incremental'
        assert report['tests'] == 25 and report['publication']
        assert all(stage['passed'] for stage in report['stages'])
        assert 'rgn.incremental-kernel' in report['selected_tests']
        selected.append(set(report['selected_tests']))
    assert len(selected) == 2 and selected[0] == selected[1]
    strict = read('strict/qualification.json')
    assert strict['passed'] and all(stage['exit'] == 0 for stage in strict['stages'])
    memcheck = archive.read('strict/memcheck.log')
    assert b'1,258 allocs, 1,258 frees' in memcheck
    assert b'0 bytes in 0 blocks' in memcheck
    assert b'ERROR SUMMARY: 0 errors' in memcheck
    bench = read('benchmarks/regression.json')
    assert bench['passed'] and not bench['failures'] and len(bench['rows']) == 21
    assert all(stage['passed'] for stage in bench['stages'])
    for row in bench['rows']:
        if not row['identical']:
            result = bench['benchmarks'][row['name']]['timing']
            assert result['passed'] and result['verdict'] == 'passed'
            assert result['reference_control']['passed']
    assert read('prototype/reference-result.json') == read('prototype/candidate-result.json')
    assert not read('prototype/candidate-result.json')['conditional_complete']
    assert not proof['large_ground_delivery_qualified'] and proof['remaining_items_closed'] == 0
print('Verified: shared kernel body, 25 contracts per OS, Clang/sanitizers/Memcheck and 21 benchmarks')
