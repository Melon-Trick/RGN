"""Verify retained source delta and exact-file red/green evidence without builds."""
import hashlib
import json
from pathlib import Path
import zipfile

root = Path(__file__).resolve().parent
manifest = json.loads((root / "manifest.json").read_text(encoding="utf-8"))
with zipfile.ZipFile(root / "evidence.zip") as archive:
    assert set(archive.namelist()) == {entry["name"] for entry in manifest["entries"]}
    for entry in manifest["entries"]:
        raw = archive.read(entry["name"])
        assert len(raw) == entry["bytes"]
        assert hashlib.sha256(raw).hexdigest() == entry["sha256"]
    old = archive.read("sources/reference-test_gui_parity.py").decode("utf-8")
    new = archive.read("sources/tools/test/test_gui_parity.py").decode("utf-8")
    assert old.replace('parents[1] / "editor/tests/gui_parity.py"',
                       'parents[2] / "modules/rgn-studio/tests/gui_parity.py"').splitlines() == new.splitlines()
    for role in ("gui-parity-red", "gui-parity-green-windows", "gui-parity-green-linux"):
        logs = [n for n in archive.namelist() if n.startswith(role + "/")
                and n.endswith("/python-test_gui_parity.log")]
        assert len(logs) == 1
        log = archive.read(logs[0]).decode("utf-8")
        if role == "gui-parity-red":
            assert "FileNotFoundError" in log
        else:
            assert "Ran 2 tests" in log and "OK" in log.splitlines()
        reports = [n for n in archive.namelist() if n.startswith(role + "/")
                   and n.endswith("/regression.json")]
        assert len(reports) == 1
        report = json.loads(archive.read(reports[0]))
        assert report["passed"] == (role != "gui-parity-red")
print("15 payloads verified; one import-path delta; exact-file red/green retained")
