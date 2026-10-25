"""Retire exactly archived closed corpus trees; SDKs/references are outside this scope."""
from pathlib import Path
import hashlib
import json
import os
import shutil

repo = Path.cwd()
scratch = repo/"build/ground-region-identity-20261025"
report = repo/"test/benchmarks/reports/ground-region-identity-20261025"
manifest = json.loads((report/"manifest.json").read_text(encoding="utf-8"))
host = "windows" if os.name == "nt" else "linux"
assert hashlib.sha256((report/"evidence.zip").read_bytes()).hexdigest() == manifest["archive"]["sha256"]
by_name = {r["path"]:r for r in manifest["evidence"]}
folders = [scratch/"corpus-windows",scratch/"rgn-region-corpus-4mawc0lq"] if os.name == "nt" else [Path("/tmp/rgn-region-corpus-4mawc0lq")]
records = []
for folder in folders:
    bound = (repo/"build").resolve() if os.name == "nt" else Path("/tmp")
    resolved = folder.resolve(strict=True)
    assert resolved.is_relative_to(bound) and resolved != bound and not folder.is_symlink()
    if os.name != "nt":
        assert folder.parent == bound and folder.name == "rgn-region-corpus-4mawc0lq"
    rows = []
    for directory, dirs, names in os.walk(folder,followlinks=False):
        for name in dirs+names:
            path = Path(directory)/name
            assert not path.is_symlink()
            assert not getattr(path,"is_junction",lambda:False)()
        for name in names:
            path = Path(directory)/name
            relative = path.relative_to(folder).as_posix()
            key = "unit/"+folder.name+"/"+relative
            stat = path.stat()
            with path.open("rb") as stream:
                digest = hashlib.file_digest(stream,"sha256").hexdigest()
            if key in by_name:
                assert digest == by_name[key]["sha256"] and stat.st_size == by_name[key]["bytes"]
                kind = "exact-archived-evidence"
            else:
                assert relative in ("reference.exe","candidate.exe","reference","candidate","client.obj","client.o","client.d"),relative
                with path.open("rb") as stream:
                    signature = stream.read(8)
                assert relative == "client.d" or signature.startswith((b"MZ",b"\x7fELF",b"\x64\x86")),relative
                kind = "reconstructible-client-or-dependency"
            rows.append({"file":relative,"bytes":stat.st_size,"mtime_ns":stat.st_mtime_ns,"sha256":digest,"kind":kind})
    records.append({"folder":str(folder),"files":rows})
for record in records:
    folder = Path(record["folder"])
    bound = (repo/"build").resolve() if os.name == "nt" else Path("/tmp")
    assert folder.resolve(strict=True).is_relative_to(bound) and folder.resolve() != bound
    for row in record["files"]:
        path = folder/row["file"]
        assert not path.is_symlink()
        current = path.stat()
        assert (current.st_size,current.st_mtime_ns) == (row["bytes"],row["mtime_ns"])
    shutil.rmtree(folder)
    record["removed"] = not folder.exists()
receipt = {"scope":host+" logical corpus bytes; no NTFS allocation or WSL VHD contraction inferred",
           "evidence_sha256":manifest["archive"]["sha256"],"directories":records,
           "removed_bytes":sum(r["bytes"] for d in records for r in d["files"]),
           "removed_files":sum(len(d["files"]) for d in records)}
(report/("retirement-"+host+".json")).write_bytes((json.dumps(receipt,indent=2)+"\n").encode())
print(json.dumps({k:v for k,v in receipt.items() if k != "directories"}))
