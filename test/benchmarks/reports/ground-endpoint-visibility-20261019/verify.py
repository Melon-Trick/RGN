"""Verify retained endpoint evidence, including actual parent report fingerprints."""
from pathlib import Path
import csv
import hashlib
import importlib.util
import json
import re
import struct
import tarfile


def load(path):
    return json.loads(path.read_text(encoding="utf-8"))


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def text_sha(path):
    return hashlib.sha256(path.read_bytes().replace(b"\r\n", b"\n")).hexdigest()


def inventory(root, record, provider):
    path = root / record["file"]
    assert path.stat().st_size == record["bytes"] and sha(path) == record["sha256"]
    expected, seen, reports, metadata = record["members"], set(), {}, {}
    report_pattern = re.compile(r"historical-(?:windows|linux)/(?:history|catalogues|bounded|large)/[^/]+/(?:report|initial|execution)\.json$")
    with tarfile.open(path, "r|gz") as archive:
        for member in archive:
            assert member.isfile() and member.name in expected and member.name not in seen
            seen.add(member.name)
            payload = archive.extractfile(member).read()
            info = expected[member.name]
            assert len(payload) == info["bytes"] and hashlib.sha256(payload).hexdigest() == info["sha256"]
            if report_pattern.fullmatch(member.name):
                reports[member.name] = (hashlib.sha256(payload).hexdigest(), provider.digest(provider.facts(json.loads(payload))))
            elif member.name.endswith("-route-observations.csv") or member.name.startswith("query-profile/") and member.name.endswith(".callgrind"):
                metadata[member.name] = payload.decode()
            elif member.name.endswith(".native.json") or member.name == "query-flame/native.json":
                metadata[member.name] = json.loads(payload)
            elif member.name.startswith("following-comparison/") and re.search(r"/(forward|reverse|mixed|retired)\.json$", member.name):
                rows = json.loads(payload)["results"]
                metadata[member.name] = {row["actor"] for row in rows if row.get("schedule_status") == 0}
            elif member.name.endswith(("qualification.json", "/regression.json", "/summary.json", "/independent-audit.json")) or member.name == "reference-facts.json":
                metadata[member.name] = json.loads(payload)
    assert seen == set(expected)
    return reports, metadata


def verify(root):
    q = load(root / "qualification.json")
    assert q["finite_scope_passed"] and q["evidence_verified"] and not q["ground_closure_allowed"]
    assert q["reference_text_newlines"] == "LF"
    provider_file = root / q["report_facts_provider"]["file"]
    assert text_sha(provider_file) == q["report_facts_provider"]["sha256"]
    # Reuse the immutable reference report-format evaluator, not archived commands.
    # Its exact hash pins the explicit CPU-field exclusions used for both roles.
    spec = importlib.util.spec_from_file_location("reference_report_facts", provider_file)
    provider = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(provider)
    parent_path = root / q["parent_qualification"]["file"]
    assert text_sha(parent_path) == q["parent_qualification"]["sha256"]
    parent = load(parent_path)
    comparisons, members = 0, 0
    for platform in ("windows", "linux"):
        label = "native-" + platform
        before, _ = inventory(parent_path.parent, parent["archives"][label], provider)
        after, metadata = inventory(root, q["archives"][label], provider)
        references = metadata["reference-facts.json"]
        assert len(before) == len(after) == len(references) == 149
        assert before.keys() == after.keys() == references.keys()
        for name, reference in references.items():
            assert before[name][0] == reference["source_sha256"]
            assert before[name][1] == after[name][1] == reference["expected_facts_sha256"]
        assert metadata[f"historical-{platform}/qualification.json"] == {"rows": 149, "passed": True}
        for family, count in (("history", 108), ("catalogues", 27), ("bounded", 8), ("large", 6)):
            rows = metadata[f"historical-{platform}/{family}/summary.json"]
            assert len(rows) == count and all(row["passed"] and not row["differences"] for row in rows)
            assert all(row["safety"] is None or row["safety"]["safety_passed"] for row in rows)
        comparisons += len(after)
        members += len(q["archives"][label]["members"])
    _, metadata = inventory(root, q["archives"]["validation"], provider)
    observations = {}
    for platform in ("windows", "linux"):
        for folder, count in (("consumers-", 94), ("final-core-", 2), ("interior-final-", 2)):
            matches = [value for name, value in metadata.items()
                       if name.startswith(folder + platform + "/") and name.endswith("/regression.json")]
            assert len(matches) == 1 and matches[0]["passed"] and matches[0]["tests"] == count
            if count == 94:
                assert matches[0]["publication"]
        rows = metadata[f"parity-{platform}/qualification.json"]["rows"]
        assert len(rows) == 3 and all(row["cases"] == 72 and row["all_metrics_identical"]
                                      and row["all_point_bits_identical"] for row in rows)
        for family in ("ground-parity", "neck-parity", "endpoint-parity"):
            ports = {}
            for port in ("C", "Java"):
                data = {}
                source = metadata[f"parity-{platform}/{family}/{port}-route-observations.csv"]
                for fields in csv.reader(source.splitlines()):
                    assert fields[0] == family
                    key = (float(fields[1]), *map(int, fields[2:5]))
                    assert key not in data
                    metrics = tuple(map(int, fields[5:11]))
                    points = tuple(struct.pack("!f", float(value)) for value in fields[11:])
                    assert len(points) == 3 * metrics[-1]
                    data[key] = metrics, points
                assert len(data) == 72
                ports[port] = data
            assert ports["C"] == ports["Java"]
            observations[platform, family] = ports["C"]
    assert observations["windows", "endpoint-parity"] == observations["linux", "endpoint-parity"]
    final = metadata["final-regression/qualification.json"]
    assert [(row["role"], row["exit"]) for row in final["rows"]] == [("reference", 1), ("candidate", 0)]
    assert final["final_fixture_sha256"] == q["source_sha256"]["native/tests/stationary_endpoint_fixture.h"]
    assert all(row["exit"] == 0 for row in metadata["sanitized/qualification.json"])
    assert all(row["exit"] == 0 for row in metadata["clang-run/qualification.json"])
    assert metadata["strict-reference/qualification.json"]["identical_diagnostic_messages"]
    assert len(metadata["strict-reference/qualification.json"]["reference_diagnostics"]) == 5
    assert len(metadata["benchmarks/summary.json"]["rows"]) == 21
    assert all(row["identical"] for row in metadata["benchmarks/summary.json"]["rows"])
    follows = metadata["following-comparison/qualification.json"]
    assert not any(row["lost_isolated_completions"] for row in follows["comparisons"])
    assert sum(len(row["completed_isolated_schedules"]) for row in follows["rows"] if row["role"] == "reference") == 41
    assert sum(len(row["completed_isolated_schedules"]) for row in follows["rows"] if row["role"] == "candidate") == 43
    for row in follows["rows"]:
        assert metadata[f"following-comparison/{row['role']}/{row['case']}.json"] == set(row["completed_isolated_schedules"])
    audits = metadata["following-audits/qualification.json"]["rows"]
    assert len(audits) == 8 and all(row["passed"] for row in audits)
    assert sum(row["completed_audited"] for row in audits) == 84
    flame = metadata["query-flame/qualification.json"]
    assert flame["passed"] and flame["all_facts_identical"] and flame["queries"] == 256
    assert flame["unknown_percent"] == 0 and not flame["lost_event_lines"]
    assert metadata["query-profile/qualification.json"]["ordinary_facts_identical"]
    query_facts = lambda row: {key: value for key, value in row.items() if key != "microseconds"}
    for case in ("ordinary", "forward", "reverse"):
        before = metadata[f"query-profile/{case}-reference.native.json"][0]
        after = metadata[f"query-profile/{case}-candidate.native.json"][0]
        if case == "ordinary":
            assert query_facts(before) == query_facts(after)
        else:
            assert before["status"] == 4 and before["pairs"] == 100000
            assert after["status"] == 0 and after["pairs"] < 100000
        for role in ("reference", "candidate"):
            counts = re.findall(r"^totals: (\d+)$", metadata[f"query-profile/{case}-{role}.callgrind"], re.M)
            row = next(row for row in metadata["query-profile/qualification.json"]["rows"] if row["case"] == case and row["role"] == role)
            assert len(counts) == 1 and int(counts[0]) == row["instructions"] > 0
    actual = metadata["query-flame/native.json"]
    expected = metadata["queries-product/forward.native.json"][0]
    assert len(actual) == 256 and all(query_facts(row) == query_facts(expected) for row in actual)
    members += len(q["archives"]["validation"]["members"])
    for source, expected in q["source_sha256"].items():
        assert q["archives"]["validation"]["members"]["sources/" + source]["sha256"] == expected
    assert comparisons == q["native_reports"] == 298
    print(f"Verified {members} retained members and {comparisons} actual parent/candidate report comparisons; finite scope only.")


if __name__ == "__main__":
    verify(Path(__file__).resolve().parent)
