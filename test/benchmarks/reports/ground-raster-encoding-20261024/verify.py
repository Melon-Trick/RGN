"""Verify the retained vertical-raster qualification without broadening its scope."""
from pathlib import Path
import argparse
import hashlib
import io
import json
import tarfile
import zipfile
import xml.etree.ElementTree as ET


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check-source", action="store_true")
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    qualified = json.loads((folder / "qualification.json").read_text())
    manifest = json.loads((folder / "manifest.json").read_text())
    for name, expected in manifest["files"].items():
        assert sha((folder / name).read_bytes()) == expected, name
    selected = qualified["selected"]
    wanted = {"reference.json", "source-qualification.json", "corpus-identity-review.json", "visual-qa.json", *selected.values()}
    beside = lambda key, name: str(Path(selected[key]).with_name(name)).replace("\\", "/")
    for key in ("red-windows", "red-linux", "engine-initial", "ports-windows", "ports-linux"):
        wanted.add(beside(key, "java.log"))
    for key in ("native-windows", "native-linux", "ports-windows", "ports-linux"):
        wanted.add(beside(key, "tests.xml"))
    for key in ("public-windows", "public-linux"):
        wanted.update(beside(key, role + ".log") for role in ("reference", "candidate"))
    wanted.update({beside("memory", "memcheck.log"), beside("memory", "asan.log"),
                   "red-extended-linux/vertical-overflow-diagnostic.log", "red-extended-linux/overflow-diagnostic.log"})
    observed, retained = {}, {}
    with zipfile.ZipFile(folder / "evidence.zip") as zipped:
        assert zipped.namelist() == ["evidence.tar.xz"]
        with tarfile.open(fileobj=io.BytesIO(zipped.read("evidence.tar.xz")), mode="r|xz") as archive:
            for member in archive:
                assert member.isfile() and member.name not in observed
                data = archive.extractfile(member).read()
                observed[member.name] = sha(data)
                if member.name in wanted:
                    retained[member.name] = data
    assert observed == manifest["archive_members"] and set(retained) == wanted
    load = lambda name: json.loads(retained[name])
    get = lambda key: load(selected[key])
    reference, source = load("reference.json"), load("source-qualification.json")
    assert qualified["passed"] and source["passed"]
    assert qualified["reference_commit"] == reference["commit"] == source["reference_commit"]
    assert qualified["native_abi"] == "1.139" and source["numeric_baseline_entries"] == 164
    assert qualified["source_manifest"] == source["source_manifest"]
    for name, expected in source["source_manifest"].items():
        assert observed["after/" + name] == expected
    for name, expected in reference["before_sources"].items():
        assert observed["before/" + name] == expected
    assert source["span_layout_tokens_unchanged"] and source["java_factory_values_unchanged"]
    assert source["legacy_consumer_assertions_preserved"] and len(source["public_headers"]) == 193
    total = 0
    for key, count in (("native-windows", 22), ("native-linux", 22), ("ports-windows", 5), ("ports-linux", 5)):
        report = get(key)
        assert report["passed"] and report["tests"] == count
        tests = ET.fromstring(retained[beside(key, "tests.xml")]).findall(".//testcase")
        assert len(tests) == count and all(not any(case.find(name) is not None for name in ("failure", "error", "skipped")) for case in tests)
        if key.startswith("native"):
            assert "rgn.ground-raster-encoding" in {case.attrib["name"] for case in tests}
            text = retained[beside(key, "tests.xml")]
            for expected in (b"span encoding comparisons: 73719", b"raw raster variants: 360",
                             b"public raster encoding refusals: 72", b"engine raster encoding refusals: 72"):
                assert expected in text
        total += count
    assert total == qualified["final_ctest_executions"] == 54
    for system in ("windows", "linux"):
        report = get("ports-" + system)
        java = next(row for row in report["stages"] if row["name"] == "java")
        assert java["passed"] and {"check", "nativeTest", "build", "verifyPublication"} <= set(java["command"])
        log = retained[beside("ports-" + system, "java.log")]
        for expected in (b"18 standalone builds, 18 Engine publications, 144 typed refusals, 36 retained route directions",
                         b"Ground mathematical bounds: 51 cases, 0 failures", b"12 exact routes, 24 genuine refusals",
                         b"24 builds, 48 route directions, 6 native refusals, 6 Engine publications, 24 transports, 48 genuine output refusals"):
            assert expected in log
        assert not get("red-" + system)["passed"]
        assert b"AssertionError: voxel representation refusal changed category" in retained[beside("red-" + system, "java.log")]
        public = get("public-" + system)
        assert public["passed"] and [row["exit"] for row in public["rows"]] == [1, 0]
        assert public["rows"][0]["sdk_sha256"] == reference["native_archives"][system]
        assert public["rows"][1]["sdk_sha256"] == source["final_native_archives"][system]
        assert b"public-height=1e+10 status=0 polygons=1 low-route=1" in retained[beside("public-" + system, "reference.log")]
        assert b"public-height=1e+10 status=2 polygons=0 low-route=0" in retained[beside("public-" + system, "candidate.log")]
        assert all(row["exit"] == 0 for row in get("corpus-" + system))
    assert not get("engine-initial")["passed"]
    assert b"AssertionError: Engine voxel representation refusal changed category" in retained[beside("engine-initial", "java.log")]
    assert len(get("review")) == 8 and all(row["exit"] == 0 for row in get("review"))
    memory = get("memory")
    assert memory["passed"] and memory["native_archive_sha256"] == source["final_native_archives"]["linux"]
    assert all(row["exit"] == 0 for row in memory["rows"])
    memcheck = retained[beside("memory", "memcheck.log")]
    assert b"7,367 allocs, 7,367 frees" in memcheck and b"0 errors from 0 contexts" in memcheck and b"0 bytes in 0 blocks" in memcheck
    assert b"runtime error:" not in retained[beside("memory", "asan.log")]
    assert b"runtime error:" in retained["red-extended-linux/vertical-overflow-diagnostic.log"]
    assert b"runtime error:" in retained["red-extended-linux/overflow-diagnostic.log"]
    corpus = load("corpus-identity-review.json")
    assert len(corpus) == 6 and sum(row["pairs"] for row in corpus) == qualified["corpus_pairs"] == 208
    assert all(not row["collisions"] and not row["unreviewed_differences"] and row["stdout_identical"] for row in corpus)
    benchmarks = get("benchmarks")
    assert benchmarks["passed"] and len(benchmarks["rows"]) == 21 and not benchmarks["failures"]
    assert sum(row["identical"] for row in benchmarks["rows"]) == 18
    assert len(benchmarks["benchmarks"]) == 3
    assert benchmarks["native_archives"] == {"reference": reference["native_archives"]["linux"], "candidate": source["final_native_archives"]["linux"]}
    assert all(row["timing"]["verdict"] == "passed" and row["timing"]["reference_control"]["passed"] for row in benchmarks["benchmarks"].values())
    assert qualified["changed_benchmark_timing"] == {name: row["timing"] for name, row in benchmarks["benchmarks"].items()}
    visual = load("visual-qa.json")
    assert visual["geometry_equal"] and visual["same_axes"] and not visual["cpu_qualification"]
    assert "horizontal conversion/clipping precision" in qualified["remaining_open"]
    if args.check_source:
        root = folder.parents[3]
        for name, expected in {**source["source_manifest"], **source["public_headers"], **source["unchanged_configuration"]}.items():
            assert sha((root / name).read_bytes()) == expected, name
        for system, tree in (("windows", "Windows/editor"), ("linux", "Linux/editor-headless")):
            assert sha((root / "build" / tree / "native/librgn_native.a").read_bytes()) == source["final_native_archives"][system]
    print(f"Verified {len(observed)} retained files:54 final CTests,FFM both OS,208 Recast pairs,21 benchmarks,public ghost-route red/green,scoped memory/review. Horizontal/global scope remains open.")


if __name__ == "__main__":
    main()
