"""Verify retained targeted Ground/Engine regression receipts, not global qualification."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source):
    root = Path(__file__).resolve().parent
    q = json.loads((root / "qualification.json").read_text())
    assert sha((root / "evidence.zip").read_bytes()) == q["archive_sha256"]
    for name, digest in q["visual_sha256"].items():
        data = (root / name).read_bytes()
        assert sha(data.replace(b"\r\n", b"\n") if name.endswith(".csv") else data) == digest
    expected = {"rgn.ground-jump-journey", "rgn.ground-jump-publication",
                "rgn.ground-jump-owned-publication", "rgn.navigation-engine",
                "rgn.engine-action-execution", "rgn.engine-async-publication"}
    publication = "publication_rejected_arrivals=24 changed_mid_flight=24 changed_after_ack=24 wrong_floor=24 fresh_support_refused=48"
    historical = "generated_ground_jump_arrivals=24 unsupported_landing=24 unknown_landing=24 wrong_landing=24 cancelled=24"
    with zipfile.ZipFile(root / "evidence.zip") as z:
        manifest = json.loads(z.read("MANIFEST.json"))
        assert set(z.namelist()) == set(manifest) | {"MANIFEST.json"}
        for name, entry in manifest.items():
            data = z.read(name)
            assert len(data) == entry["bytes"] and sha(data) == entry["sha256"], name
        for label, receipt_name in q["receipts"].items():
            receipt = json.loads(z.read(receipt_name))
            assert not receipt["selection"]["java"] and not receipt["selection"]["python"]
            if label == "red":
                assert not receipt["passed"]
                assert receipt["selected_tests"] == ["rgn.ground-jump-owned-publication"]
                log = z.read(str(Path(receipt_name).with_name("tests.log")).replace("\\", "/"))
                assert b"world invalidation cannot mask a physical refusal in status" in log
                continue
            assert receipt["passed"] and all(s["passed"] for s in receipt["stages"])
            assert set(receipt["selected_tests"]) == expected
            xml = str(Path(receipt_name).with_name("tests.xml")).replace("\\", "/")
            cases = {c.get("name"): c for c in ET.fromstring(z.read(xml)).iter("testcase")}
            assert set(cases) == expected and all(c.find("failure") is None for c in cases.values())
            for name in ("rgn.ground-jump-publication", "rgn.ground-jump-owned-publication"):
                assert cases[name].find("system-out").text.strip() == publication
            assert cases["rgn.ground-jump-journey"].find("system-out").text.strip() == historical
        review = json.loads(z.read(q["review"]))
        assert review["passed"] and len(review["runs"]) == 7
        assert all(r["exit_code"] == 0 for r in review["runs"])
        memory = json.loads(z.read("scratch/memory/result.json"))
        assert memory["exit_code"] == 0
        stderr = z.read("scratch/memory/stderr.log")
        assert b"in use at exit: 0 bytes in 0 blocks" in stderr
        assert b"ERROR SUMMARY: 0 errors" in stderr
        for name in ("config/navigation.schema.json", "native/include/rgn/native_api.h"):
            assert z.read("before/" + name).replace(b"\r\n", b"\n") == z.read("after/" + name).replace(b"\r\n", b"\n")
        for name, digest in q["source_sha256"].items():
            assert sha(z.read("after/" + name).replace(b"\r\n", b"\n")) == digest
            if check_source:
                assert sha((root.parents[3] / name).read_bytes().replace(b"\r\n", b"\n")) == digest
    print("ground-owned-landing: targeted red/green, two adapters x 144 cases and 120 historical outcomes per OS verified")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--check-source", action="store_true")
    verify(parser.parse_args().check_source)
