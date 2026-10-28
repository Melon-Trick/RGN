"""Verify input identity and reused journeys without waiving failed historical controls."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def binary32(values):
    return b"".join(struct.pack("<f", float(v)) for v in values)


def native_observations(text):
    context = None
    pending = None
    ordinal = 0
    rows = []
    for line in text.splitlines():
        fields = dict(re.findall(r"(\w+)=([^ ]+)", line))
        if line.startswith("historical_context "):
            assert pending is None
            context = (int(fields["phase"]), int(fields["streamed"]), fields["edit"].split(","))
            ordinal = 0
        elif line.startswith("historical_pose="):
            assert pending is None and context is not None
            pending = {"phase": context[0], "streamed": context[1], "edit": context[2], "ordinal": ordinal,
                       "start": fields["historical_pose"].split(","), "goal": fields["goal"].split(","),
                       "plan": int(fields["plan"]), "segments": int(fields["segments"]), "departure": int(fields["departure"]),
                       "anchor": fields["anchor"].split(",") if "anchor" in fields else None}
            ordinal += 1
        elif pending is not None and "reservation_gate=" in line:
            pending["original_outcome"] = ("arrived" if "reserved_replan_steps=" in line else
                                           "initial_refused" if "baseline_motion_refused" in line else "unsupported")
            rows.append(pending)
            pending = None
    assert pending is None and len(rows) == 32
    return rows


def verify(check_source=False):
    d = Path(__file__).resolve().parent
    q = json.loads((d / "qualification.json").read_text())
    previous = d.parent / q["reuse_report"]
    assert sha((d / "evidence.zip").read_bytes()) == q["archive_sha256"]
    assert sha((previous / "evidence.zip").read_bytes()) == q["reuse_archive_sha256"]
    assert q["input_identity_with_committed_producer_passed"] and not q["historical_full_reproduction_passed"]
    subprocess.run([sys.executable, str(previous / "verify.py")], check=True)
    for name, digest in q["visual_sha256"].items():
        data = (d / name).read_bytes()
        assert sha(data.replace(b"\r\n", b"\n") if name.endswith(".csv") else data) == digest
    with zipfile.ZipFile(d / "evidence.zip") as z, zipfile.ZipFile(previous / "evidence.zip") as old:
        manifest = json.loads(z.read("MANIFEST.json"))
        assert set(z.namelist()) == set(manifest) | {"MANIFEST.json"}
        for name, entry in manifest.items():
            data = z.read(name)
            assert len(data) == entry["bytes"] and sha(data) == entry["sha256"], name
        obj = lambda name: json.loads(z.read(name))
        reconstruction = obj("scratch/reconstructed.json")
        comparison = obj("scratch/input-comparison.json")
        result = obj("scratch/reference-result.json")
        assert result["passed"] and not result["source_mismatches_after_run"]
        assert {v["name"] for v in result["runs"]} == {"build", "dungeon", "walk", "links"}
        assert all(v["exit_code"] == 0 and not v["running"] for v in result["runs"])
        assert all(v["elapsed_seconds"] < 600 for v in result["runs"] if v["name"] != "build")
        assert obj("scratch/strict-control.json")["exit_code"] == 1
        differences = [v for c in reconstruction["controls"].values() for v in c["differences"]]
        assert len(differences) == 10 and {v["field"] for v in differences} == {"checked_points", "unsupported_points"}
        assert not comparison["strict_historical_summary_reproduction_passed"]
        assert len(obj("scratch/source-audit.json")["mismatches"]) == 7
        blobs = obj("scratch/provenance-blob-audit.json")
        assert len(blobs) == 7 and sum(v["historical_blobs_checked"] for v in blobs.values()) == 413
        assert all(not v["matches"] and v["blobs_skipped_large"] == 0 for v in blobs.values())
        assert obj("scratch/original-build-failure/reference-result.json")["runs"][0]["exit_code"] == 1
        assert b"potential null pointer dereference" in z.read("scratch/original-build-failure/build.stdout")
        assert z.read("reference-build/build.ninja").count(b"-fno-inline") == 1
        assert b"-Werror" in z.read("reference-build/build.ninja")
        maps = {**obj("scratch/observation-manifest.json"), **obj("scratch/compatibility-manifest.json")}
        assert len(maps) == 4
        for name, v in maps.items():
            assert sha(z.read("reference-after/" + name)) == v["after_sha256"]
        oldq = json.loads((previous / "qualification.json").read_text())
        assert comparison["current_sdk_unchanged"] == q["current_sdk_sha256"] == json.loads(old.read("scratch/sdk-final.json"))
        totals = {key: {"raw_valid": 0, "raw_refused": 0, "anchored_arrivals": 0} for key in q["old_counts"]}
        fixture = "test/fixtures/coordination/reserved-ground-20261028/"
        for kind, rows in reconstruction["cases"].items():
            observed = native_observations(z.read("scratch/" + kind + ".stdout").decode())
            assert len(rows) == len({(v["phase"], v["streamed"], v["ordinal"]) for v in rows}) == 32
            csv_bytes = z.read("after/" + fixture + kind + ".csv").replace(b"\r\n", b"\n")
            assert csv_bytes == old.read("after/" + fixture + kind + ".csv").replace(b"\r\n", b"\n")
            current = {(int(v[1]), int(v[2]), int(v[0])): v for v in csv.reader(line for line in io.StringIO(csv_bytes.decode()) if not line.startswith("#"))}
            for a, b in zip(rows, observed):
                for key in ["start", "goal", "edit"]:
                    assert binary32(a[key]) == binary32(b[key])
                for key in ["phase", "streamed", "ordinal", "original_outcome", "plan", "segments", "departure"]:
                    assert a[key] == b[key]
                assert (a["anchor"] is None) == (b["anchor"] is None)
                if a["anchor"] is not None:
                    assert binary32(a["anchor"]) == binary32(b["anchor"])
                v = current[(a["phase"], a["streamed"], a["ordinal"])]
                assert binary32(a["start"] + a["goal"]) == binary32(v[4:10])
                assert binary32(a["edit"]) == binary32(v[13:16])
                entry = totals[a["original_outcome"]]
                entry["raw_valid" if int(v[3]) else "raw_refused"] += 1
                entry["anchored_arrivals"] += 1
                if a["original_outcome"] == "unsupported":
                    assert a["plan"] == 1 and a["segments"] == a["departure"] == 0
            for platform, log in oldq["complete_pinned_logs"].items():
                text = old.read(log).decode().replace("\r\n", "\n")
                body = re.search(r"Testing: rgn\.ground-reserved-pinned\." + kind + r"\n(.*?)<end of output>", text, re.S)[1]
                events = re.findall(r"pinned_case=(\d+) phase=(\d+) streamed=(\d+) raw_valid=(\d+) anchored_arrival=1", body)
                assert len(events) == 32, (kind, platform)
                for ordinal, phase, streamed, raw in events:
                    assert current[(int(phase), int(streamed), int(ordinal))][3] == raw
        assert totals == {"arrived": {"raw_valid": 41, "raw_refused": 0, "anchored_arrivals": 41},
                          "initial_refused": {"raw_valid": 1, "raw_refused": 19, "anchored_arrivals": 20},
                          "unsupported": {"raw_valid": 18, "raw_refused": 17, "anchored_arrivals": 35}}
        for name, digest in q["behavior_source_sha256"].items():
            assert digest == oldq["source_sha256"][name]
        for name, digest in q["source_sha256"].items():
            assert sha(z.read("after/" + name).replace(b"\r\n", b"\n")) == digest
            if check_source:
                assert sha((d.parents[3] / name).read_bytes().replace(b"\r\n", b"\n")) == digest
        if check_source:
            for platform, path in {"windows": "build/Windows/editor/native/librgn_native.a", "linux": "build/Linux/editor-headless/native/librgn_native.a"}.items():
                assert sha((d.parents[3] / path).read_bytes()) == q["current_sdk_sha256"][platform]
    print("historical-reserved: 96 reconstructed input identities and reused journeys verified; full historical reproduction remains FAILED")


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--check-source", action="store_true")
    verify(p.parse_args().check_source)
