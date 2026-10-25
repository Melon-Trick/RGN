"""Retire only the four completed /tmp mirrors owned by this Vulkan include review."""
from pathlib import Path
import hashlib
import json
import os
import stat
import subprocess

root = Path.cwd()
base = Path(__file__).resolve().parent
report = root / "test/benchmarks/reports/vulkan-include-boundary-20261025"
pairs = [
    ('rgn-vulkan-include-before-3endy0pn', 'before/linux'),
    ('rgn-vulkan-include-after-fkrlvd0p', 'preparation/after-before-indent-linux'),
    ('rgn-vulkan-include-after-vx_kg3x5', 'after/linux'),
    ('rgn-vulkan-include-development-4_qcjioj', 'rgn-vulkan-include-development-4_qcjioj'),
]
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
processes = subprocess.check_output(["ps", "-eo", "pid,args"], text=True)
receipts = []
for name, relative in pairs:
    live = Path("/tmp") / name
    mirror = base / relative
    assert live.resolve(strict=True).parent == Path("/tmp") and not live.is_symlink()
    assert mirror.is_dir() and not mirror.is_symlink()
    assert str(live) not in processes, "A live command still uses the scratch"
    paths = []
    for folder, dirs, files in os.walk(live, followlinks=False):
        for item in dirs + files:
            path = Path(folder) / item
            assert not path.is_symlink()
            assert path.resolve().is_relative_to(live)
        for item in files:
            path = Path(folder) / item
            assert stat.S_ISREG(path.lstat().st_mode)
            relative = path.relative_to(live)
            retained = mirror / relative
            assert retained.is_file() and not retained.is_symlink()
            digest = sha(path)
            assert digest == sha(retained)
            paths.append({"path": relative.as_posix(), "bytes": path.stat().st_size,
                          "sha256": digest})
    assert {p.relative_to(mirror).as_posix() for p in mirror.rglob("*") if p.is_file()} == {r["path"] for r in paths}
    receipts.append({"source": str(live), "mirror": mirror.relative_to(root).as_posix(),
                     "files": paths, "removed": False})
assert all(str(Path("/tmp") / name) not in subprocess.check_output(["ps", "-eo", "pid,args"], text=True)
           for name, relative in pairs)
for row in receipts:
    live = Path(row["source"])
    for item in row["files"]:
        path = live / item["path"]
        assert sha(path) == item["sha256"] and path.stat().st_size == item["bytes"]
    for item in row["files"]:
        (live / item["path"]).unlink()
    for path in sorted((p for p in live.rglob("*") if p.is_dir()),
                       key=lambda p: len(p.parts), reverse=True):
        assert not path.is_symlink() and path.resolve().is_relative_to(live)
        path.rmdir()
    live.rmdir()
    row["removed"] = True
result = {"directories": receipts,
          "bytes": sum(r["bytes"] for d in receipts for r in d["files"]),
          "scope": "Exact completed mirrors only; Linux logical bytes, no WSL VHD contraction claimed"}
(report / "retirement-linux.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
print("Removed four completed exact Linux mirrors:", result["bytes"], "logical bytes")
