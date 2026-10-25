"""Verify the typed Win32 loader fix and the exact hardware consumer scope."""
from pathlib import Path
import argparse
import csv
import hashlib
import io
import json
import xml.etree.ElementTree as ET
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--check-source", action="store_true")
parser.add_argument("--check-build", action="store_true")
args = parser.parse_args()
folder = Path(__file__).resolve().parent
root = folder.parents[3]
digest = lambda data: hashlib.sha256(data).hexdigest()
q = json.loads((folder / "qualification.json").read_text(encoding="utf-8"))
assert len(q["categories"]) == 4
assert not q["full_cmake_gpu_sdk_qualified"] and not q["gpu_c_java_execution_qualified"]
assert not q["gpu_performance_gain_qualified"]
assert digest((folder / "evidence.zip").read_bytes()) == q["evidence_sha256"]
with zipfile.ZipFile(folder / "evidence.zip") as z:
    manifest = json.loads(z.read("manifest.json"))
    assert set(z.namelist()) == set(manifest) | {"manifest.json"}
    for name, item in manifest.items():
        data = z.read(name)
        assert len(data) == item["bytes"] and digest(data) == item["sha256"], name
    before_source = z.read("sources/before.cpp")
    after_source = z.read("sources/after.cpp")
    old = '''        if (library)
            getProc = reinterpret_cast<PFN_vkGetInstanceProcAddr>(
                GetProcAddress(library, "vkGetInstanceProcAddr"));'''
    new = '''        if (library) {
            const auto address = GetProcAddress(library, "vkGetInstanceProcAddr");
            static_assert(sizeof(getProc) == sizeof(address));
            // Win32 returns a generic function pointer for this exact export.
            // Preserve its representation and the Khronos calling convention;
            // the existing library owner keeps its code alive through all calls.
            // NOLINTNEXTLINE(bugprone-bitwise-pointer-cast)
            getProc = std::bit_cast<PFN_vkGetInstanceProcAddr>(address);
        }'''
    expected = before_source.decode().replace("    #ifdef _WIN32\n", "    #ifdef _WIN32\n        #include <bit>\n", 1)
    assert expected.count(old) == 1
    assert expected.replace(old, new).encode() == after_source
    assert digest(after_source) == q["source_sha256"]
    assert b"return std::bit_cast<Function>(address);" in z.read("plugin-symbol-contract.cpp")
    old_windows = json.loads(z.read("before-windows.json"))
    assert old_windows["rows"][2]["compile_exit"] == 1
    assert b"-Werror=cast-function-type" in z.read("before-windows-enabled.log")
    unchanged = 0
    for host in ["windows", "linux"]:
        before = json.loads(z.read("before-" + host + ".json"))
        after = json.loads(z.read("matrix/" + host + "/matrix.json"))
        assert before["source_sha256"] == digest(before_source)
        assert after["source_sha256"] == digest(after_source) and after["passed_compile"]
        assert len(before["rows"]) == len(after["rows"]) == 3
        for left, right in zip(before["rows"], after["rows"], strict=True):
            state = left["state"]
            assert state == right["state"]
            assert right["compile_exit"] == right["preprocess_exit"] == 0
            assert right["object_sha256"] is not None
            assert "-Werror" in right["compile_command"]
            assert not any(a.startswith("-Wno-") for a in right["compile_command"])
            if host == "linux" or state != "one":
                assert left["object_sha256"] == right["object_sha256"]
                assert left["preprocess_sha256"] == right["preprocess_sha256"]
                unchanged += 1
            if host == "linux":
                assert right["tidy_exit"] == 0
                assert not z.read("matrix/linux/" + state + ".tidy.log")
    assert unchanged == q["unchanged_variant_objects"] == 5
    assert q["compile_states"] == 6 and q["linux_strict_states"] == 3
    for name in ["runtime-windows", "corpus-windows"]:
        receipt = json.loads(z.read(name + "/receipt.json"))
        assert receipt["link_exit"] == 0 and all(r["exit"] == 0 for r in receipt["runs"])
        map_name = "compute-enabled.map" if name == "runtime-windows" else "compute-corpus-enabled.map"
        link_map = z.read(name + "/" + map_name)
        assert digest(link_map) == receipt["map_sha256"]
        assert b"vulkan_unavailable.cpp.obj" not in link_map
        assert b"vulkan-win32-symbol-20261025/after/windows/one.obj" in link_map.replace(b"\\", b"/")
    for backend in ["cpu", "gpu"]:
        raw = z.read("runtime-windows/" + backend + ".log")
        assert b"compute contracts passed" in raw and b"arithmetic=11030" in raw
    assert q["hardware_device"].encode() in z.read("runtime-windows/gpu.log")
    assert b"Vulkan backend is not compiled" in z.read("runtime-windows/configured-unavailable.log")
    comparisons = json.loads(z.read("corpus-comparison.json"))
    requests = successes = exports = 0
    for entry in comparisons:
        scene = entry["scene"]
        rows = {backend: list(csv.DictReader(io.StringIO(z.read("corpus-windows/" + scene + "-" + backend + ".csv").decode())))
                for backend in ["cpu", "vulkan"]}
        assert len(rows["cpu"]) == len(rows["vulkan"]) == entry["variants_per_backend"] == 8
        for a, b in zip(rows["cpu"], rows["vulkan"], strict=True):
            assert {k:v for k,v in a.items() if k not in ("field_ms", "ledger_bytes")} == {k:v for k,v in b.items() if k not in ("field_ms", "ledger_bytes")}
        assert {(r["ground"], r["edited"], r["reverse"]) for r in rows["cpu"]} == {(str(a),str(b),str(c)) for a in [0,1] for b in [0,1] for c in [0,1]}
        count = sum(int(r["requests"]) for r in rows["cpu"])
        passed = sum(int(r["successes"]) for r in rows["cpu"])
        assert count == entry["requests_per_backend"] and passed == entry["successes_per_backend"]
        requests += count
        successes += passed
        for suffix in ["-field.csv", "-field.csv.ground.csv"]:
            assert z.read("corpus-windows/" + scene + "-cpu" + suffix) == z.read("corpus-windows/" + scene + "-vulkan" + suffix)
            exports += 1
    assert requests == q["external_requests_per_backend"] == 512
    assert successes == q["external_successes_per_backend"] == 488
    assert requests - successes == q["external_refusals_per_backend"] == 24
    assert exports == q["identical_field_exports"] == 4
    exercised = json.loads(z.read("policy-exercised.json"))
    final = json.loads(z.read("policy-final.json"))
    assert exercised == final
    assert final["scopes"]["compute-core"] == {"targets":["rgn.compute","rgn.compute-corpus"], "tests":["compute","compute-corpus.dungeon","compute-corpus.undulating"], "java":False,"python":False}
    selftest = json.loads(z.read("development-selftest.json"))
    assert selftest["passed"] and selftest["tests"] == q["development_selftests"] == 17
    assert selftest["failures"] == selftest["errors"] == selftest["skipped"] == 0
    previous = json.loads(z.read("before-native.json"))
    current = json.loads(z.read("after-native.json"))
    for old, new in zip(previous["rows"], current, strict=True):
        assert old["host"] == new["host"] and old["sdk"] == new["sdk"]
        assert len(new["sdk"]["members"]) == q["sdk_members_per_os"] == 427
        if args.check_build:
            assert digest((root / new["sdk"]["path"]).read_bytes()) == new["sdk"]["sha256"]
            for item in new["shared"]:
                assert digest((root / item["path"]).read_bytes()) == item["sha256"]
    guards = previous["guards"]
    assert len(guards["public_headers"]) == q["public_headers"] == 193
    assert len(guards["configuration"]) == q["configuration_files"] == 3
    if args.check_source:
        assert (root / "native/src/planning/incremental/compute/vulkan_field.cpp").read_bytes().replace(b"\r\n",b"\n") == after_source
        assert json.loads((root / "tools/test/development.json").read_text(encoding="utf-8")) == final
        for name, value in {**guards["public_headers"], **guards["configuration"], **q["shader_inputs"]}.items():
            assert digest((root / name).read_bytes()) == value
        for name, value in q["consumer_sources"].items():
            assert digest((root / name).read_bytes().replace(b"\r\n",b"\n")) == value
    for host in ["windows", "linux"]:
        prefix = "feedback/" + host + "/"
        data = json.loads(z.read(prefix + "regression.json"))
        assert data["passed"] and all(r["passed"] and r["exit_code"] == 0 for r in data["stages"])
        tests = ET.fromstring(z.read(prefix + "tests.xml"))
        assert int(tests.attrib["tests"]) == q["feedback"][host]["tests"] == 12
        assert int(tests.attrib["failures"]) == int(tests.attrib["skipped"]) == 0
        assert len(tests.findall("testcase")) == 12
        java = z.read(prefix + "java.log")
        for marker in [b"> Task :nativeTest", b"> Task :verifyPublication", b"BUILD SUCCESSFUL", b"RGN Java binding test suite passed"]:
            assert marker in java
    for name, value in q["retirement_receipts"].items():
        assert digest((folder / name).read_bytes()) == value
    retired = json.loads((folder / "retirement-windows.json").read_text(encoding="utf-8"))
    assert retired["removed"]
    assert sum(r["bytes"] for r in retired["files"]) == retired["removed_bytes"] == 31842313
    assert retired["owner_before_retirement_bytes"] == 33525810
    assert retired["owner_after_retirement_bytes"] == 1683497
    closed_executables = 0
    for item in retired["files"]:
        name = item["path"]
        if name.endswith(".exe"):
            receipt = json.loads(z.read(name.split("/")[0] + "/receipt.json"))
            assert item["sha256"] == receipt["binary_sha256"]
            closed_executables += 1
        else:
            member = name.removeprefix("receipt-input/")
            data = z.read(member)
            assert len(data) == item["bytes"] and digest(data) == item["sha256"]
    assert closed_executables == 2
    linux = json.loads((folder / "retirement-linux.json").read_text(encoding="utf-8"))
    assert len(linux["directories"]) == 2 and all(d["removed"] for d in linux["directories"])
    assert sum(r["bytes"] for d in linux["directories"] for r in d["files"]) == linux["bytes"] == 627072
assert q["remaining"] == {"checked":120,"open":102,"closed_by_this_unit":0}
print("Verified four categories:6 compiler states,3 strict states,AMD/CPU11030 arithmetic cases,512 physical requests perbackend with24refusals,24contracts+FFM,17runner tests;default SDKs unchanged.")
