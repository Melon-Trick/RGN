"""Verify the bounded shared-scene campaign, without extraction or a rebuild."""
from pathlib import Path
import csv, hashlib, io, json, lzma, re, tarfile
def sha(value): return hashlib.sha256(value).hexdigest()
def main():
    report = Path(__file__).resolve().parent
    index = json.loads((report / 'archive.json').read_text())
    archive = report / index['archive']
    assert archive.stat().st_size == index['bytes'] and sha(archive.read_bytes()) == index['sha256']
    files = {}
    with tarfile.open(archive, 'r:xz') as stream:
        for name, entry in index['files'].items():
            raw = stream.extractfile(entry['member']).read()
            assert len(raw) == entry['bytes'] and sha(raw) == entry['sha256']
            files[name] = raw
    def raw(name): return files[name] if name in files else lzma.decompress(files[name + '.xz'])
    def text(name): return raw(name).decode().replace('\r\n', '\n')
    def data(name): return json.loads(raw(name))
    q = data('qualification.json')
    for platform in ('windows', 'linux'):
        assert data(f'initial-{platform}/command.json')['returncode'] == 1
        assert data(f'final-{platform}/command.json')['returncode'] == 0
        native = text(f'final-{platform}/native.log')
        assert native.count('Test Passed.') == 5
        outputs = dict(re.findall(r'\d+/\d+ Test: ([^\n]+)\n.*?\nOutput:\n-+\n(.*?)<end of output>', native, re.S))
        assert set(outputs) == {'rgn.lab-shared-scene-' + str(i) for i in range(5)}
        for category in range(5):
            value = outputs['rgn.lab-shared-scene-' + str(category)]
            actual = q[platform]['categories'][str(category)]
            assert sha(value.encode()) == actual['native_output_sha256']
            rows = [{k: float(v) for k, v in re.findall(r'(\w+)=([\d.eE+-]+)', line)} for line in value.splitlines() if line.startswith('shared_scene ')]
            assert rows == actual['rows'] and len(rows) == 24
            assert {r['variant'] for r in rows} == set(range(24))
            assert {r['scale'] for r in rows} == {.5, 1, 2}
            for row in rows:
                assert row['category'] == category and row['contacts'] > 0 and row['control_contacts'] == 0
                assert row['response_delta'] > .01 * row['scale']
                assert row['updates'] == row['control_updates'] == 64
                assert category != 4 or row['terrain_contacts'] > 0
            assert f'shared_scene_summary category={category} pairs=24 bodies=3 updates=3072 unsupported_capture=1' in value
            assert actual['contacts'] == sum(int(r['contacts']) for r in rows)
            assert actual['minimum_response_delta_per_scale'] == min(r['response_delta'] / r['scale'] for r in rows)
        inputs = data(f'final-{platform}/inputs.json')
        assert inputs == q[platform]['inputs'] and len(inputs) == 2
        for name, digest in inputs.items():
            assert sha(raw(f'final-{platform}/source/{name}').replace(b'\r\n', b'\n')) == digest
        assert q[platform]['physical_updates'] == 15360 and q[platform]['pairs'] == 120 and q[platform]['source_refusals'] == 5
        builds = [n.removesuffix('.xz') for n in files if n.startswith(f'final-{platform}/development/') and (n.endswith('/build.log') or n.endswith('/build.log.xz'))]
        assert len(builds) == 1 and 'shared_scene_tests.cpp' in text(builds[0]) and 'Linking CXX' in text(builds[0])
    reviews, formats = data('review-final/results.json'), data('format.json')
    for name, digest in q['production_unchanged'].items():
        assert sha(raw('unchanged/' + name)) == digest
    cmake = text('final-windows/source/test/lab/CMakeLists.txt')
    start = cmake.index('# Real shared contacts, distinct from the independent-World service cohort.')
    end = cmake.index('if(RGN_NATIVE_ENABLE_GROUND)', start)
    assert cmake[:start] + cmake[end:] == text('original-CMakeLists.txt')
    assert q['cmake_addition_only']
    assert len(reviews) == 2 and len(formats) == 1
    for row in reviews:
        assert row['returncode'] == 0 and row['lf_sha256'] == q['windows']['inputs'][row['source']] == q['linux']['inputs'][row['source']]
        assert formats[0]['passed'] and formats[0]['lf_sha256'] == row['lf_sha256']
    render = data('render.json')
    assert render['returncode'] == 0 and render['qualification_sha256'] == sha(raw('qualification.json'))
    assert render['csv_sha256'] == sha(raw('contacts.csv')) and render['png_sha256'] == sha((report / 'contacts.png').read_bytes())
    table = list(csv.reader(io.StringIO(text('contacts.csv'))))
    assert len(table) == 6
    for i, row in enumerate(table[1:]):
        a, b = [q[p]['categories'][str(i)] for p in ('windows', 'linux')]
        assert row[1:] == [str(a['contacts']), str(b['contacts']), f"{a['minimum_response_delta_per_scale']:.3f}", f"{b['minimum_response_delta_per_scale']:.3f}"]
    storage = json.loads((report / 'storage.json').read_text())
    assert storage['logical_files'] == len(files) and storage['logical_bytes'] == sum(map(len, files.values())) <= 8388608
    assert not storage['overrun'] and not storage['linux']['present']
    print('PASS: five shared contact categories/OS, 120 controlled pairs and 15360 Updates/OS; typed refusals, two source reviews, provenance and figure retained.')
if __name__ == '__main__': main()
