"""Verify the focused initial-observation experiment; never infer a host relocation."""
import argparse
import hashlib
import json
from pathlib import Path
import shlex
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def cases(text):
    return [dict(v.split('=', 1) for v in shlex.split(line))
            for line in text.splitlines() if line.startswith('case=')]


def verify(check_source=False):
    d = Path(__file__).resolve().parent
    q = json.loads((d / 'qualification.json').read_text())
    assert sha((d / 'evidence.zip').read_bytes()) == q['archive_sha256']
    with zipfile.ZipFile(d / 'evidence.zip') as z:
        manifest = json.loads(z.read('MANIFEST.json'))
        assert set(z.namelist()) == set(manifest) | {'MANIFEST.json'}
        for name, item in manifest.items():
            b = z.read(name)
            assert len(b) == item['bytes'] and sha(b) == item['sha256'], name
        for stage in ['first-step-linux', 'linux']:
            result = json.loads(z.read('scratch/' + stage + '/result.json'))
            assert [x['name'] for x in result['runs']] == ['compile', 'dungeon', 'walk', 'links']
            assert all(x['exit_code'] == 0 for x in result['runs'])
        for scene, refused in [('dungeon', 2), ('walk', 18), ('links', 16)]:
            first = z.read('scratch/first-step-linux/' + scene + '.stdout').decode()
            full = z.read('scratch/linux/' + scene + '.stdout').decode()
            rows = cases(first)
            assert len(rows) == 32 and rows == cases(full)
            assert sum(x['raw_valid'] == '0' for x in rows) == refused
            assert all(x['projected_valid'] == '1' for x in rows)
            assert full.count('projected_journey_complete case=') == refused
            assert full.count('reservation_gate=accepted reserved_replan_steps=') == refused
            assert full.count('reserved_group_goals=admitted') == refused
        failed = json.loads(z.read('scratch/compile-refused/result.json'))
        assert failed['runs'][0]['exit_code'] == 1
        assert b'GroundStreamingSettings' in z.read('scratch/compile-refused/compile.stderr')
        docs = [n for n in manifest if n.startswith('scratch/docs/') and n.endswith('/regression.json')]
        assert len(docs) == 1
        docs_result = json.loads(z.read(docs[0]))
        assert docs_result['passed'] and docs_result['scope'] == 'docs'
        for name, digest in q['source_sha256'].items():
            assert sha(z.read('source/' + name).replace(b'\r\n', b'\n')) == digest
            if check_source:
                assert sha((d.parents[3] / name).read_bytes().replace(b'\r\n', b'\n')) == digest, name
    if check_source:
        sdk = d.parents[3] / q['sdk_path']
        with sdk.open('rb') as stream:
            assert hashlib.file_digest(stream, 'sha256').hexdigest() == q['sdk_sha256']
    assert q['first_step_counts'] == {'raw_valid': 60, 'raw_refused': 36, 'projected_valid': 96}
    assert q['projected_full_journeys'] == 36 and not q['global_qualification']
    print('initial-pose-contract: Linux experiment verified; raw refusals and host authority preserved')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-source', action='store_true')
    verify(parser.parse_args().check_source)
