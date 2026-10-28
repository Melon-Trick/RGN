"""Verify this dated, component-only corpus evidence; optionally check current sources."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    root = Path(__file__).resolve().parent
    q = json.loads((root / "qualification.json").read_text())
    for name, digest in q["visual_sha256"].items():
        data = (root / name).read_bytes()
        assert sha(data.replace(b"\r\n", b"\n") if name.endswith(".csv") else data) == digest
    with (root / "metrics.csv").open(newline="") as f:
        metrics = list(csv.DictReader(f))
    assert [(m["Anchored arrivals"], m["Raw valid"], m["Raw refused"]) for m in metrics] == [("32/32", "30", "2"), ("32/32", "14", "18"), ("32/32", "16", "16")]
    assert sha((root / "evidence.zip").read_bytes()) == q["archive_sha256"]
    with zipfile.ZipFile(root / "evidence.zip") as z:
        manifest = json.loads(z.read("MANIFEST.json"))
        assert set(z.namelist()) == set(manifest) | {"MANIFEST.json"}
        for name, entry in manifest.items():
            data = z.read(name)
            assert len(data) == entry["bytes"] and sha(data) == entry["sha256"], name

        def obj(name):
            return json.loads(z.read(name))

        def cases(receipt):
            name = str(Path(receipt).with_name("tests.xml")).replace("\\", "/")
            return list(ET.fromstring(z.read(name)).iter("testcase"))

        first = q["receipts"]["first-windows"]
        assert not obj(first)["passed"]
        failures = [c for c in cases(first) if c.find("failure") is not None]
        assert len(failures) == 1 and failures[0].get("name") == "rgn.ground-corpus.undulating-links"
        isolated = q["receipts"]["isolated-windows"]
        assert not obj(isolated)["passed"]  # Input writer environment failure is retained.
        old_links = next(c for c in cases(isolated) if c.get("name") == "rgn.ground-corpus.undulating-links")
        assert old_links.find("failure") is None and float(old_links.get("time")) < 600
        for platform, log in q["complete_pinned_logs"].items():
            text = z.read(log).decode()
            chunks = re.findall(r"Testing: rgn\.ground-reserved-pinned\.(\w+)\n(.*?)<end of output>", text.replace("\r\n", "\n"), re.S)
            assert {key for key, _ in chunks} == {"dungeon", "walk", "links"}, platform
            for kind, body in chunks:
                rows = re.findall(r"pinned_case=(\d+) phase=(\d+) streamed=(\d+) raw_valid=(\d+) anchored_arrival=1", body)
                assert len(rows) == len({v[:3] for v in rows}) == 32, (platform, kind)
                raw = {"dungeon": 30, "walk": 14, "links": 16}[kind]
                assert sum(int(v[3]) for v in rows) == raw
                assert f"pinned_anchored_arrivals=32 raw_valid={raw} raw_refused={32-raw}" in body
                assert body.count("reserved_replan_steps=") == 32
                assert body.count("reserved_group_goals=admitted") == 32
                assert body.count("reserved_fine_formation=admitted") == 32
        for key in ["inputs-windows", "linux"]:
            receipt = q["receipts"][key]
            assert obj(receipt)["passed"] and all(s["passed"] for s in obj(receipt)["stages"])
            assert all(c.find("failure") is None for c in cases(receipt))
            gate = next(c for c in cases(receipt) if c.get("name") == "rgn.ground-reserved-inputs")
            assert "reserved_input_contracts=17" in gate.find("system-out").text
        linux = obj("scratch/linux/result.json")
        assert linux["functional_and_changed_helpers_passed"]
        assert all(v["exit_code"] == (1 if v["name"] == "cognitive" else 0) for v in linux["runs"])
        assert not obj("scratch/linux/cognitive-scope.json")["new_or_increased"]
        assert obj("scratch/audit.json")["historical"]["total"] == {"arrived": 41, "initial_refused": 20, "unsupported": 35, "motion_refused": 0}
        for v in obj("scratch/policy-provenance.json"):
            assert sha(z.read("scratch/" + v["policy"])) == v["sha256"]
            assert obj("scratch/" + v["receipt"])["policy_sha256"] == v["sha256"]
        assert obj("scratch/sdk-final.json") == obj("scratch/sdk-identity.json")
        fixture = "after/test/fixtures/coordination/reserved-ground-20261028/"
        for name, digest in obj(fixture + "provenance.json")["files"].items():
            assert sha(z.read(fixture + name).replace(b"\r\n", b"\n")) == digest
        for name, digest in q["source_sha256"].items():
            assert sha(z.read("after/" + name).replace(b"\r\n", b"\n")) == digest
            if check_source:
                assert sha((root.parents[3] / name).read_bytes().replace(b"\r\n", b"\n")) == digest
    print("reserved-pinned: 96 anchored journeys/OS, 17 input checks/OS, retained failures and unchanged SDK verified; historical case remains open")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--check-source", action="store_true")
    verify(parser.parse_args().check_source)
