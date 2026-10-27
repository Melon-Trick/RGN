"""Audit retained failures and private trials; never turn them into navigation passes."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    report = Path(__file__).resolve().parent
    q = json.loads((report / "qualification.json").read_text())
    assert digest((report / "evidence.zip").read_bytes()) == q["archive_sha256"]
    with zipfile.ZipFile(report / "evidence.zip") as z:
        manifest = json.loads(z.read("MANIFEST.json"))
        assert set(z.namelist()) == set(manifest) | {"MANIFEST.json"}
        for name, entry in manifest.items():
            data = z.read(name)
            assert len(data) == entry["bytes"] and digest(data) == entry["sha256"], name

        def raw(name):
            return z.read("scratch/" + name)

        def obj(name):
            return json.loads(raw(name))

        def one(folder, leaf):
            names = [n for n in manifest if n.startswith("scratch/" + folder + "/")
                     and n.endswith("/" + leaf)]
            assert len(names) == 1, names
            return z.read(names[0])

        for folder, count in (("windows", 3), ("linux/development", 3),
                              ("review-windows", 2), ("review-linux/development", 2)):
            record = json.loads(one(folder, "regression.json"))
            tests = ET.fromstring(one(folder, "tests.xml"))
            assert record["passed"] is False and len(record["selected_tests"]) == count
            assert int(tests.attrib["tests"]) == count and int(tests.attrib["failures"]) == 2
            failed = {case.attrib["name"] for case in tests.findall("testcase")
                      if case.find("failure") is not None}
            assert failed == {"rgn.ground-corpus.undulating-walk", "rgn.ground-corpus.undulating-links"}
            if folder.startswith("review-"):
                text = ET.tostring(tests).decode()
                assert "baseline_status=4 baseline_steps=16384 replan_status=4" in text
        win = obj("windows-sdk-after.json")
        linux = obj("review-linux/result.json")
        assert win["identical"] and win["before"] == win["after"]
        assert linux["sdk_before_sha256"] == linux["sdk_after_sha256"]

        for name in ("minimal-run.stdout", "minimal-linux/run.stdout"):
            rows = list(csv.DictReader(io.StringIO(raw(name).decode())))
            assert len(rows) == 12
            assert len({(row["origin"], row["plane"], row["sign"]) for row in rows}) == 12
            assert all(row["curved"] == row["physical"] == "1" and row["arrived"] == row["refused"] == "0"
                       and row["frames"] == "2048" for row in rows)
        rows = list(csv.DictReader(io.StringIO(raw("coupled-run.stdout").decode())))
        assert len(rows) == 12 and all(row["arrived"] == row["physical"] == row["curved"] == "1"
                                      and row["refused"] == "0" for row in rows)
        assert {int(row["frames"]) for row in rows} == {119, 121}
        coupled = obj("coupled-corpus-result.json")
        assert coupled["experimental"] and not coupled["integrated"]
        assert [(run["name"], run["exit_code"]) for run in coupled["runs"]] == [("link", 0), ("dungeon", 1)]
        trial = obj("trial-stopped.json")
        assert trial["verdict"] == "rejected" and trial["completed"][-1]["exit_code"] == 1
        assert trial["uncompleted"] == ["undulating-walk", "undulating-links"]
        assert obj("baseline-result.json")["base"] == "1313b41d"
        assert obj("baseline-result.json")["runs"][-1]["exit_code"] == 1
        assert "baseline_status=4 baseline_steps=16384" in raw("baseline.stderr").decode()

        inventory = obj("inventory-summary.json")
        assert inventory["dungeon"]["selected"] == inventory["undulating-walk"]["selected"] == 32
        assert inventory["dungeon"]["counts"] == {"arrived": 30, "geometric_no_path": 32, "initial_refusal": 2}
        assert inventory["undulating-walk"]["counts"] == {"arrived": 12, "budget_refusal": 2, "initial_refusal": 18}
        assert inventory["undulating-links"]["completed"] is False
        projection = list(csv.DictReader(io.StringIO(raw("projection.csv").decode())))
        late = [row for row in projection if int(row["tick"]) >= 10]
        assert len(late) > 100
        assert {row["projected"] for row in late} == {"0.473853886"}
        assert {row["preview"] for row in late} == {"2.47385383"}
        for name, sha in q["source_sha256"].items():
            assert digest(z.read("after/" + name).replace(b"\r\n", b"\n")) == sha
            if check_source:
                assert digest((report.parents[3] / name).read_bytes().replace(b"\r\n", b"\n")) == sha
    print("reserved-corpus: failures, reference and rejected trials verified; navigation remains incomplete")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-source", action="store_true")
    verify(parser.parse_args().check_source)
