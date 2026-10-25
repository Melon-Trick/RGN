"""Verify the conditional include scope without promoting the Windows GPU refusal."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import xml.etree.ElementTree as ET
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--check-source", action="store_true")
parser.add_argument("--check-build", action="store_true")
parser.add_argument("--check-headers", action="store_true")
args = parser.parse_args()
folder = Path(__file__).resolve().parent
root = folder.parents[3]
digest = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
assert len(q["categories"]) == 4
assert q["enabled_windows_compile_passed"] is False and q["full_gpu_runtime_qualified"] is False
assert digest((folder / "evidence.zip").read_bytes()) == q["evidence_sha256"]
with zipfile.ZipFile(folder / "evidence.zip") as z:
    manifest = json.loads(z.read("manifest.json"))
    assert set(z.namelist()) == set(manifest) | {"manifest.json"}
    for name, row in manifest.items():
        data = z.read(name)
        assert len(data) == row["bytes"] and digest(data) == row["sha256"], name
    before_source = z.read("sources/before.cpp")
    after_source = z.read("sources/after.cpp")
    lines = before_source.decode().splitlines()
    guard = "#if defined(RGN_NATIVE_ENABLE_VULKAN) && RGN_NATIVE_ENABLE_VULKAN"
    assert lines[14] == guard
    expected = [guard] + [("    " + line if line.startswith("#include ") else line)
                          for line in lines[:14]] + lines[15:]
    assert ("\n".join(expected) + "\n").encode() == after_source
    assert digest(after_source) == q["source_sha256"]
    plan = json.loads(z.read("plan.json"))
    assert digest(before_source) == plan["source_sha256"]
    headers = json.loads(z.read("headers-provenance.json"))
    shader = json.loads(z.read("shader-manifest.json"))
    assert headers["archive_sha256"] == shader["headers_archive_sha256"] == plan["expected_headers_zip_sha256"]
    assert plan["headers_version"] == shader["headers_version"] == "Khronos Vulkan-Headers v1.3.295"
    assert len(headers["members"]) == len({r["path"] for r in headers["members"]}) == 13
    if args.check_headers:
        for item in headers["members"]:
            local = root / "build/vulkan-include-boundary-20261025" / item["path"]
            assert local.stat().st_size == item["bytes"] and digest(local.read_bytes()) == item["sha256"]
    findings = json.loads(z.read("original-findings.json"))
    assert findings["source"] == plan["source"]
    assert len(findings["diagnostics"]) == q["original_diagnostics"] == 12
    raw = z.read("original-lint.log").decode()
    assert all(d["message"] in raw for d in findings["diagnostics"])
    compiled = 0
    for host in ["windows", "linux"]:
        before = json.loads(z.read("matrix/before/" + host + "/matrix.json"))
        after = json.loads(z.read("matrix/after/" + host + "/matrix.json"))
        assert before["source_sha256"] == digest(before_source)
        assert after["source_sha256"] == digest(after_source)
        assert len(before["rows"]) == len(after["rows"]) == q["compile_matrix_states_per_os"] == 3
        for old, new in zip(before["rows"], after["rows"], strict=True):
            state = old["state"]
            assert state == new["state"]
            expected_exit = 1 if host == "windows" and state == "one" else 0
            assert old["compile_exit"] == new["compile_exit"] == expected_exit
            assert old["preprocess_exit"] == new["preprocess_exit"] == 0
            for row in [old, new]:
                assert "-Werror" in row["compile_command"]
                assert not any(a.startswith("-Wno-") for a in row["compile_command"])
                macro = [a for a in row["compile_command"] if a.startswith("-DRGN_NATIVE_ENABLE_VULKAN=")]
                assert macro == ([] if state == "undefined" else ["-DRGN_NATIVE_ENABLE_VULKAN=" + ("1" if state == "one" else "0")])
            if state == "one":
                assert old["preprocess_sha256"] == new["preprocess_sha256"]
                assert old["preprocess_bytes"] == new["preprocess_bytes"] > 0
            else:
                assert old["preprocess_bytes"] > 0 and new["preprocess_bytes"] == 0
            if expected_exit == 0:
                assert old["object_sha256"] == new["object_sha256"] is not None
                assert old["object_bytes"] == new["object_bytes"] > 0
                compiled += 1
            else:
                assert old["object_sha256"] is None and new["object_sha256"] is None
                original = z.read("matrix/before/windows/one.compile.log")
                assert original == z.read("matrix/after/windows/one.compile.log")
                assert b"-Werror=cast-function-type" in original and b"GetProcAddress" in original
            if host == "linux":
                assert old["tidy_exit"] == (0 if state == "one" else 1)
                assert new["tidy_exit"] == 0
                assert not z.read("matrix/after/linux/" + state + ".tidy.log")
                old_log = z.read("matrix/before/linux/" + state + ".tidy.log")
                errors = re.findall(rb"error:.*misc-include-cleaner", old_log)
                assert len(errors) == (0 if state == "one" else 12)
    assert compiled == q["compilable_states_preserved"] == 5
    assert q["linux_strict_passed_states"] == 3
    baseline = json.loads(z.read("before-native.json"))
    current = json.loads(z.read("after-native.json"))
    assert len(baseline["rows"]) == len(current) == 2
    for old, new in zip(baseline["rows"], current, strict=True):
        assert old["host"] == new["host"] and old["sdk"] == new["sdk"]
        assert len(new["sdk"]["members"]) == q["sdk_members_per_os"] == 427
        if new["host"] == "linux":
            assert old["shared"] == new["shared"]
        if args.check_build:
            assert digest((root / new["sdk"]["path"]).read_bytes()) == new["sdk"]["sha256"]
            for item in new["shared"]:
                assert digest((root / item["path"]).read_bytes()) == item["sha256"]
    guards = baseline["guards"]
    assert len(guards["public_headers"]) == q["public_headers"] == 193
    assert len(guards["configuration"]) == q["configuration_files"] == 3
    if args.check_source:
        assert (root / plan["source"]).read_bytes().replace(b"\r\n", b"\n") == after_source
        assert (root / ".clang-tidy").read_bytes().replace(b"\r\n", b"\n") == z.read("clang-tidy.yaml").replace(b"\r\n", b"\n")
        for name, value in {**guards["public_headers"], **guards["configuration"]}.items():
            assert digest((root / name).read_bytes()) == value
    for host in ["windows", "linux"]:
        prefix = "feedback/" + host + "/"
        data = json.loads(z.read(prefix + "regression.json"))
        assert data["passed"] and all(r["passed"] and r["exit_code"] == 0 for r in data["stages"])
        tests = ET.fromstring(z.read(prefix + "tests.xml"))
        assert int(tests.attrib["tests"]) == q["feedback"][host]["tests"] == 25
        assert int(tests.attrib["failures"]) == int(tests.attrib["skipped"]) == 0
        assert len(tests.findall("testcase")) == 25
        java = z.read(prefix + "java.log")
        for marker in [b"> Task :nativeTest", b"> Task :verifyPublication", b"BUILD SUCCESSFUL",
                       b"RGN Java binding test suite passed"]:
            assert marker in java
    for name, value in q["retirement_receipts"].items():
        assert digest((folder / name).read_bytes()) == value
    windows = json.loads((folder / "retirement-windows.json").read_text(encoding="utf-8"))
    assert windows["removed"] and len(windows["files"]) == 101
    assert {r["path"] for r in windows["files"]} == set(z.namelist())
    for item in windows["files"]:
        data = z.read(item["path"])
        assert len(data) == item["bytes"] and digest(data) == item["sha256"]
    assert sum(r["bytes"] for r in windows["files"]) == windows["bytes"] == 1616358
    linux = json.loads((folder / "retirement-linux.json").read_text(encoding="utf-8"))
    assert len(linux["directories"]) == 4 and all(r["removed"] for r in linux["directories"])
    assert sum(f["bytes"] for d in linux["directories"] for f in d["files"]) == linux["bytes"] == 867454
assert q["remaining"] == {"checked": 120, "open": 102, "closed_by_this_unit": 0}
print("Verified guarded include scope:3 strict Linux states,5 compilable states identical,2 enabled preprocessors identical,50 contracts/FFM;Windows enabled refusal preserved.")
