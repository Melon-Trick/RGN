from pathlib import Path
import hashlib
import json
import tarfile

report = Path(__file__).resolve().parent
index = json.loads((report / "archive.json").read_text())
archive = report / index["archive"]
assert archive.stat().st_size == index["bytes"]
assert hashlib.sha256(archive.read_bytes()).hexdigest() == index["sha256"]
with tarfile.open(archive, "r:xz") as stream:
    for name, entry in index["files"].items():
        raw = stream.extractfile(entry["member"]).read()
        assert len(raw) == entry["bytes"], name
        assert hashlib.sha256(raw).hexdigest() == entry["sha256"], name
print("Verified diagnostic archive:", len(index["files"]), "logical files")
