"""Verify the two-test native landing/publication scope and unchanged SDK."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source=False):
    d = Path(__file__).resolve().parent
    q = json.loads((d / "qualification.json").read_text())
    assert sha((d / "evidence.zip").read_bytes()) == q["archive_sha256"]
    for name, digest in q["visual_sha256"].items():
        data = (d / name).read_bytes()
        assert sha(data.replace(b"\r\n", b"\n") if name.endswith(".csv") else data) == digest
    historical = "generated_ground_jump_arrivals=24 unsupported_landing=24 unknown_landing=24 wrong_landing=24 cancelled=24"
    publication = "publication_rejected_arrivals=24 changed_mid_flight=24 changed_after_ack=24 wrong_floor=24 fresh_support_refused=48"
    with zipfile.ZipFile(d / "evidence.zip") as z:
        manifest = json.loads(z.read("MANIFEST.json"))
        assert set(z.namelist()) == set(manifest) | {"MANIFEST.json"}
        for name, entry in manifest.items():
            data = z.read(name)
            assert len(data) == entry["bytes"] and sha(data) == entry["sha256"], name
        obj = lambda name: json.loads(z.read(name))
        policy = z.read("scratch/development.json")
        expected = {"rgn.ground-jump-journey", "rgn.ground-jump-publication"}
        for key, name in q["receipts"].items():
            receipt = obj(name)
            assert receipt["policy_sha256"] == sha(policy)
            assert not receipt["selection"]["java"] and not receipt["selection"]["python"]
            if key == "windows":
                assert not receipt["passed"]
                assert next(v for v in receipt["stages"] if v["name"] == "build")["exit_code"] == 1
                build = z.read(str(Path(name).with_name("build.log")).replace("\\", "/"))
                assert b"unable to deduce" in build and b"std::optional<rgn::MotionPlan>" in build
                continue
            assert receipt["passed"] and all(v["passed"] for v in receipt["stages"])
            xml = str(Path(name).with_name("tests.xml")).replace("\\", "/")
            cases = {v.get("name"): v for v in ET.fromstring(z.read(xml)).iter("testcase")}
            assert set(cases) == ({"rgn.ground-jump-journey"} if key == "baseline-windows" else expected)
            assert set(receipt["selected_tests"]) == set(cases)
            assert all(v.find("failure") is None and float(v.get("time")) < 120 for v in cases.values())
            assert cases["rgn.ground-jump-journey"].find("system-out").text.strip() == historical
            if key != "baseline-windows":
                assert cases["rgn.ground-jump-publication"].find("system-out").text.strip() == publication
        review = obj("scratch/review/result.json")
        assert review["passed"] and len(review["runs"]) == 7 and all(v["exit_code"] == 0 for v in review["runs"])
        assert obj("scratch/sdk-before.json") == obj("scratch/sdk-after.json") == q["current_sdk_sha256"]
        assert obj("scratch/production-source-identity.json")["exit_code"] == 0
        assert obj("scratch/policy-input-refusal.json")["exit_code"] == 1
        assert obj("after/tools/test/development.json")["scopes"]["ground-landing-publication"] == json.loads(policy)["scopes"]["landing-publication"]
        assert z.read("before/config/navigation.schema.json").replace(b"\r\n", b"\n") == z.read("after/config/navigation.schema.json").replace(b"\r\n", b"\n")
        for name, digest in q["source_sha256"].items():
            assert sha(z.read("after/" + name).replace(b"\r\n", b"\n")) == digest
            if check_source:
                assert sha((d.parents[3] / name).read_bytes().replace(b"\r\n", b"\n")) == digest
        if check_source:
            for platform, name in {"windows": "build/Windows/editor/native/librgn_native.a", "linux": "build/Linux/editor-headless/native/librgn_native.a"}.items():
                assert sha((d.parents[3] / name).read_bytes()) == q["current_sdk_sha256"][platform]
    print("ground-landing-publication: two tests/OS, 144 new cases plus 120 historical outcomes/OS, strict reviews and unchanged SDK verified")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--check-source", action="store_true")
    verify(parser.parse_args().check_source)
