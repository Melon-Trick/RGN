"""Verify the scoped snapshot-seam fixture repair and its retained negative control."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    d = Path(__file__).resolve().parent
    q = json.loads((d / 'qualification.json').read_text())
    assert sha((d / 'evidence.zip').read_bytes()) == q['archive_sha256']
    with zipfile.ZipFile(d / 'evidence.zip') as z:
        manifest = json.loads(z.read('MANIFEST.json'))
        assert set(z.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, v in manifest.items():
            b = z.read(name)
            assert len(b) == v['bytes'] and sha(b) == v['sha256'], name
        for prefix, expected in [('original-provider', 1), ('provider', 0)]:
            runs = json.loads(z.read('scratch/' + prefix + '-result.json'))['runs']
            assert all(v['exit_code'] == 0 for v in runs if not v['name'].startswith('run-'))
            assert all(v['exit_code'] == expected for v in runs if v['name'].startswith('run-'))
            assert z.read('scratch/' + prefix + '-run-before.stdout') == z.read('scratch/' + prefix + '-run-candidate.stdout')
        assert b'speed=0x1.f9475ep+1' in z.read('scratch/original-provider-run-before.stdout')
        for platform in ['windows', 'linux']:
            root = ET.fromstring(z.read('tests/' + platform + '.xml'))
            selected = [v for v in root.iter('testcase') if v.get('name') == 'rgn.provider-link-motion']
            assert len(selected) == 1 and selected[0].find('failure') is None
        review = json.loads(z.read('scratch/review-qualified-linux/result.json'))['runs']
        assert all(v['exit_code'] == 0 for v in review if v['name'].startswith('provider_link_motion_tests-'))
        assert b"complexity of 39 (threshold 25)" in z.read('scratch/review-pre-extraction-linux/provider_link_motion_tests-cognitive.stdout')
        for name, digest in q['source_sha256'].items():
            assert sha(z.read('after/' + name).replace(b'\r\n', b'\n')) == digest
            if check_source:
                assert sha((d.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == digest
    print('provider-seam-control: scoped fixture, baseline refusal and unsplit control verified')


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('--check-source', action='store_true')
    verify(p.parse_args().check_source)
