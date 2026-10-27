"""Check retained type-explicitation evidence only."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main(check_source):
    report = Path(__file__).resolve().parent
    q = json.loads((report / 'qualification.json').read_text())
    assert sha((report / 'evidence.zip').read_bytes()) == q['archive_sha256']
    with zipfile.ZipFile(report / 'evidence.zip') as z:
        manifest = json.loads(z.read('MANIFEST.json'))
        assert set(z.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, entry in manifest.items():
            data = z.read(name)
            assert sha(data) == entry['sha256'] and len(data) == entry['bytes'], name
        for phase, code, count in [('before', 1, 6), ('after', 0, 0)]:
            d = json.loads(z.read('scratch/' + phase + '/result.json'))
            assert d['exit_code'] == code and d['double_promotion_errors'] == count
        for host in ['windows-final', 'linux']:
            prefix = 'scratch/' + host + '/'
            files = [n for n in manifest if n.startswith(prefix) and n.endswith('/regression.json')]
            assert len(files) == 1
            d = json.loads(z.read(files[0]))
            assert d['passed'] and set(d['selected_tests']) == {'rgn.velocity-envelope', 'rgn.controller-frontier'}
            xml = ET.fromstring(z.read(files[0].replace('regression.json', 'tests.xml')))
            assert xml.attrib['tests'] == '2' and xml.attrib['failures'] == '0'
            assert not xml.findall('.//failure') and not xml.findall('.//error')
            output = ET.tostring(xml)
            assert b'tangent_continuation_variants=216' in output
            assert b'ground_frontier_arrivals=24 braking_prefix_holds=0' in output
        before = json.loads(z.read('scratch/sdk-before.json'))
        after = json.loads(z.read('scratch/sdk-after.json'))
        assert before == after and len(before) == 2
        original = z.read('scratch/before.h').decode().replace('\r\n', '\n')
        final = z.read('source-after.h').decode()
        begin = final.index('    const std::array<double, 3> v{')
        end = final.index('    const kinematic_lattice_detail::Spheres spheres{', begin)
        converted, count = re.subn(r'static_cast<double>\((velocity|acceleration)\.([xyz])\)',
                                   r'\1.\2', final[begin:end])
        assert count == 6
        restored = final[:begin] + converted + final[end:]
        assert re.sub(r'\s+', '', original) == re.sub(r'\s+', '', restored)
        assert sha(final.encode()) == q['source_sha256']
        if check_source:
            current = (report.parents[3] / q['source']).read_text(encoding='utf-8')
            assert sha(current.encode()) == q['source_sha256']
    print('PASS: six diagnostics removed; two direct contracts per OS; SDK bytes unchanged.')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--check-source', action='store_true')
    main(p.parse_args().check_source)
