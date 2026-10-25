"""Verify dated retirement receipts; --local also reopens retained containers."""
import argparse
import hashlib
import json
import lzma
from pathlib import Path
import tarfile
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument('--local', action='store_true')
args = parser.parse_args()
BASE = Path(__file__).resolve().parent
ROOT = BASE.parents[3]
summary = json.loads((BASE / 'summary.json').read_text(encoding='utf-8'))


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def local_archive(path, size, digest):
    target = ROOT / path
    assert target.is_relative_to(ROOT / 'build')
    assert target.stat().st_size == size and sha(target) == digest
    return target


payload = BASE / 'evidence.zip'
assert sha(payload) == summary['evidence_sha256']
with zipfile.ZipFile(payload) as proof:
    entries = summary['evidence_members']
    assert sorted(proof.namelist()) == sorted(row['name'] for row in entries)
    for row in entries:
        with proof.open(row['name']) as stream:
            assert hashlib.file_digest(stream, 'sha256').hexdigest() == row['sha256']
        assert proof.getinfo(row['name']).file_size == row['bytes']
    read = lambda name: json.loads(proof.read(name))
    for phase in ('before', 'after'):
        inventory = read('inventory-' + phase + '.json')
        assert all(summary[phase][key] == inventory[key] for key in ('root', 'free_bytes', 'build_bytes'))
        assert summary[phase]['largest'] == inventory['entries'][:12]
    closed = read('closed-manifest.json')
    assert closed['removed'] and len(closed['targets']) == 8
    assert len({r['path'] for r in closed['files']}) == len(closed['files'])
    assert sum(r['bytes'] for r in closed['files']) == summary['closed_removed_bytes'] == closed['removed_bytes']
    retained = [r for r in closed['files'] if r['kind'] == 'retained-input-output']
    assert len(retained) == summary['closed_retained_files']
    if args.local:
        archive = local_archive(closed['archive'], closed['archive_bytes'], closed['archive_sha256'])
        with zipfile.ZipFile(archive) as saved:
            assert sorted(saved.namelist()) == sorted(r['path'] for r in retained)
            for row in retained:
                with saved.open(row['path']) as stream:
                    assert hashlib.file_digest(stream, 'sha256').hexdigest() == row['sha256']
        assert all(not (ROOT / 'build' / name).exists() for name in closed['targets'])
    original = replacement = decoded = members = 0
    assert len(summary['repacked_receipts']) == 8
    for name in summary['repacked_receipts']:
        receipt = read(name)
        assert receipt['removed'] and receipt['verified']
        assert len({r['name'] for r in receipt['members']}) == len(receipt['members'])
        assert sum(r['bytes'] for r in receipt['members']) == receipt['decoded_bytes']
        original += receipt['source_bytes']
        replacement += receipt['archive_bytes']
        decoded += receipt['decoded_bytes']
        members += len(receipt['members'])
        if args.local:
            assert not (ROOT / 'build' / receipt['source']).exists()
            archive = local_archive('build/' + receipt['archive'], receipt['archive_bytes'], receipt['archive_sha256'])
            with tarfile.open(archive, 'r|xz') as saved:
                for member, row in zip(saved, receipt['members'], strict=True):
                    assert member.isfile() and member.name == row['name'] and member.size == row['bytes']
                    with saved.extractfile(member) as stream:
                        assert hashlib.file_digest(stream, 'sha256').hexdigest() == row['sha256']
    assert (original, replacement, decoded, members) == tuple(summary[k] for k in
        ('repacked_original_bytes', 'repacked_archive_bytes', 'repacked_decoded_bytes', 'repacked_members'))
    raw = read('raw-containers.json')
    assert len(raw) == 2 and all(r['verified'] and r['removed'] for r in raw)
    if args.local:
        for row in raw:
            assert not (ROOT / row['source']).exists()
            archive = local_archive(row['archive'], row['archive_bytes'], row['archive_sha256'])
            with lzma.open(archive, 'rb') as stream:
                assert hashlib.file_digest(stream, 'sha256').hexdigest() == row['source_sha256']
    linux, extra = read('linux-retirement.json'), read('linux-extra-retirement.json')
    assert extra['removed']
    assert sum(r['bytes'] for r in linux['directories']) == linux['removed_bytes']
    assert sum(r['bytes'] for r in extra['files']) == extra['linux_removed_bytes']
    assert linux['removed_bytes'] + extra['linux_removed_bytes'] == summary['linux_removed_bytes']
    if args.local:
        archive = local_archive('build/storage-final-20261025/' + extra['archive'],
                                extra['archive_bytes'], extra['archive_sha256'])
        with zipfile.ZipFile(archive) as saved:
            expected = [r for r in extra['files'] if r['kind'] == 'retained-input-output']
            assert sorted(saved.namelist()) == sorted(r['path'] for r in expected)
            for row in expected:
                with saved.open(row['path']) as stream:
                    assert hashlib.file_digest(stream, 'sha256').hexdigest() == row['sha256']
    checks = read('historical-verification.json')
    assert len(checks) == 7 and all(r['exit_code'] == 0 for r in checks)
    assert len(read('preserved-inputs.json')) == 27
assert summary['remaining'] == {'checked': 120, 'open': 102, 'closed_by_this_unit': 0}
retirement = json.loads((BASE / 'payload-retirement.json').read_text(encoding='utf-8'))
assert retirement['removed']
assert retirement['retained_archive_sha256'] == summary['evidence_sha256']
assert retirement['files'] == summary['evidence']['files'] == len(summary['evidence_members'])
assert retirement['bytes'] == summary['evidence']['source_bytes'] == sum(r['bytes'] for r in summary['evidence_members'])
if args.local:
    assert not (ROOT / retirement['path']).exists()
print('Verified storage retirement receipts' + (' and retained local contents' if args.local else ''))
