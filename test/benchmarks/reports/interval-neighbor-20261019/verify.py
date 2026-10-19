"""Verify finite interval evidence, preserving Ground refusals and qualification scope."""
from pathlib import Path
import hashlib
import json
import tarfile


def digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True, separators=(",", ":"),
                                    allow_nan=False).encode()).hexdigest()


def facts(value):
    for key in ["build_ms", "build_phases_ms", "ground_stages_ns", "last_audit_ms", "last_step_ms"]:
        value.pop(key, None)
    for actor in value["agents"]:
        actor.pop("query_ms", None)
    value["reservations"].pop("recovery_ms", None)
    value.get("formation", {}).pop("calculation_ms", None)
    return value


def verify(root):
    qualification = json.loads((root / "qualification.json").read_text(encoding="utf-8"))
    total = 0
    native_reports = 0
    for label, record in qualification["archives"].items():
        path = root / record["file"]
        assert path.stat().st_size == record["bytes"]
        assert hashlib.sha256(path.read_bytes()).hexdigest() == record["sha256"]
        with tarfile.open(path, "r:gz") as archive:
            expected = record["members"]
            assert len(archive.getmembers()) == len(expected)
            assert set(archive.getnames()) == set(expected)

            def read(name):
                return json.load(archive.extractfile(name))

            references = read("reference-facts.json") if label.startswith("native-") else {}
            if references:
                assert len(references) == 149
                native_reports += len(references)
            for member in archive:
                assert member.isfile()
                payload = archive.extractfile(member).read()
                assert len(payload) == expected[member.name]["bytes"]
                assert hashlib.sha256(payload).hexdigest() == expected[member.name]["sha256"]
                if member.name in references:
                    assert digest(facts(json.loads(payload))) == references[member.name]["expected_facts_sha256"]
            if label.startswith("native-"):
                for platform in [record["platform"]]:
                    assert read(f"historical-{platform}/qualification.json") == {"rows": 149, "passed": True}
                    for family, count in [("history", 108), ("catalogues", 27), ("bounded", 8), ("large", 6)]:
                        rows = read(f"historical-{platform}/{family}/summary.json")
                        assert len(rows) == count and all(row["passed"] and not row["differences"] for row in rows)
                        assert all(row["safety"] is None or row["safety"]["safety_passed"] for row in rows)
            else:
                for platform, count in [("windows", 2), ("linux", 4)]:
                    evidence = read(f"oracle-{platform}/qualification.json")
                    assert evidence["passed"] and len(evidence["rows"]) == count
                    assert all(row["exit"] == 0 and "1054976" in row["stdout"] for row in evidence["rows"])
                    assert all(row["fixture_sha256"] == qualification["test_fixture_sha256"] for row in evidence["rows"])
                for folder in ["consumers-windows", "consumers-linux-headless"]:
                    name = next(name for name in expected if name.startswith(folder + "/") and name.endswith("/regression.json"))
                    evidence = read(name)
                    assert evidence["passed"] and evidence["tests"] == 89 and evidence["publication"]
                assert read("benchmark-gate/regression.json")["passed"]
                timing = read("query-timing/regression.json")
                assert timing["passed"] and len(timing["workloads"]) == 4
                for row in timing["workloads"].values():
                    assert row["inner_timing"]["passed"] and row["process_timing"]["passed"]
                benchmark_rows = read("benchmarks/summary.json")["rows"]
                assert len(benchmark_rows) == 21
                assert [row["name"] for row in benchmark_rows if not row["identical"]] == ["navigation-engine", "avoidance"]
                for platform in ["windows", "linux"]:
                    members = read(f"archive-members-{platform}.json")
                    assert len(members["candidate"]) == 407 and len(members["changed"]) == 1
                    final = qualification["final_object_identity"][platform]
                    assert final["bit_identical"]
                    assert final["final_object_sha256"] == members["candidate"][members["changed"][0]]["sha256"]
                    assert final["final_header_sha256"] == qualification["native_source_sha256"]
                    assert final["final_fixture_sha256"] == qualification["test_fixture_sha256"]
                assert expected["sources/native/internal/rgn/framework/math/detail/binary64_interval.h"]["sha256"] == qualification["native_source_sha256"]
                assert expected["sources/native/tests/binary64_interval_fixture.h"]["sha256"] == qualification["test_fixture_sha256"]
                assert all(row["exit"] == 0 for row in read("strict/qualification.json")["rows"])
                profile = read("flame-32768/qualification.json")
                assert profile["passed"] and not profile["native_fact_differences"]
                assert profile["unknown_percent"] == 0 and not profile["lost_event_lines"]
                assert not read("flame/qualification.json")["passed"]
                raw = [name for name in expected if name.startswith("query-timing/native/") and name.endswith(".native.json")]
                preliminary = [name for name in raw if name.replace("query-timing/", "query-timing-schema-refused/", 1) in expected]
                for name in preliminary:
                    original = name.replace("query-timing/", "query-timing-schema-refused/", 1)
                    assert expected[name] == expected[original]
                # copytree retained the first refused adapter's warmup. Its
                # independently retained file identifies it; no native output is
                # deleted or counted among the subsequent controlled samples.
                assert len(preliminary) == 1
                raw = [name for name in raw if name not in preliminary]
                assert len(raw) == 104
                for name in raw:
                    rows = read(name)
                    metadata = read(name.replace(".native.json", ".meta.json"))
                    values = [{key: value for key, value in row.items() if key != "microseconds"} for row in rows]
                    assert len(values) == 8 and all(value == values[0] for value in values)
                    assert digest(values) == metadata["result_sha256"]
            total += len(expected)
    assert qualification["evidence_verified"] and qualification["finite_scope_passed"]
    assert native_reports == qualification["native_reports"] == 298
    assert not qualification["ground_closure_allowed"]
    split = qualification["archive_split"]
    assert hashlib.sha256(split["source"].encode()).hexdigest() == split["source_sha256"]
    print(f"{total} membres vérifiés ; 298 comparaisons conservées ; périmètre fini, Ground reste ouvert.")


if __name__ == "__main__":
    verify(Path(__file__).resolve().parent)
