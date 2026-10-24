"""Validate retained incomplete evidence; never certify the blocked CPU gate."""

import hashlib
import io
import json
from pathlib import Path
import tarfile
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    folder = Path(__file__).resolve().parent
    manifest = json.loads((folder / "manifest.json").read_text(encoding="utf-8"))
    for name, expected in manifest["files"].items():
        assert digest((folder / name).read_bytes()) == expected, name
    with zipfile.ZipFile(folder / "evidence.zip") as archive:
        with tarfile.open(fileobj=io.BytesIO(archive.read("evidence.tar.xz")), mode="r:xz") as tar:
            members = tar.getmembers()
            assert all(member.isfile() for member in members)
            assert len(members) == len({member.name for member in members})
            assert {member.name for member in members} == set(manifest["archive_members"])
            for member in members:
                assert digest(tar.extractfile(member).read()) == manifest["archive_members"][member.name], member.name
    data = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
    assert not data["qualified"] and not data["cpu_qualified"]
    assert data["prototype_not_integrated"] and data["final_ctest_executions"] == 64
    assert data["corpus_pairs"] == 208 and data["benchmark_entries"] == 21
    assert data["original_failures"] and data["affinity_failures"]
    print("Incomplete Ground evidence verified; CPU gate remains open, prototype not integrated.")


if __name__ == "__main__":
    main()
