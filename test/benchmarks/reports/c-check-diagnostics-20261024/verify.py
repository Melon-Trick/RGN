"""Verify shared C check diagnostics without claiming the four public initializer alerts resolved."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def body(text):
    lines = []
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith("#include") or line.startswith("#define TEST_STRINGIFY"):
            continue
        if line.startswith('fprintf(stderr, "line %d: %s\\n", __LINE__, #value);'):
            line = "RGN_TEST_CHECK_FAILURE(stderr, #value); " + chr(92)
        if line.startswith('fputs("line " TEST_STRINGIFY(__LINE__) ": " #value "\\n", stderr);'):
            line = "RGN_TEST_CHECK_FAILURE(stderr, #value); " + chr(92)
        lines.append(re.sub(r"\s+\\$", lambda _: " " + chr(92), line))
    return lines


def errors(z, prefix):
    result = []
    for name in z.namelist():
        if name.startswith(prefix) and name.endswith(".log"):
            for line in z.read(name).decode().splitlines():
                match = re.match(r"(.+?):(\d+):(\d+): error: (.*)", line)
                if match:
                    result.append(tuple(match.groups()))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-source", action="store_true")
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    q = json.loads((folder / "qualification.json").read_text())
    assert q["passed"] and len(q["categories"]) == 5
    archive = folder / "evidence.zip"
    assert digest(archive.read_bytes()) == q["evidence_sha256"]
    with zipfile.ZipFile(archive) as z:
        manifest = json.loads(z.read("manifest.json"))
        assert set(z.namelist()) == set(manifest) | {"manifest.json"}
        for name, row in manifest.items():
            data = z.read(name)
            assert digest(data) == row["sha256"] and len(data) == row["bytes"]
        for source in q["consumer_sources"]:
            assert body(z.read("sources/before/" + source).decode()) == body(
                z.read("sources/after/" + source).decode()), source
        helper = "native/tests/c_api_test_check.h"
        marker = b"// The argument is evaluated once"
        assert z.read("sources/before/" + helper).split(marker)[1] == z.read(
            "sources/after/" + helper).split(marker)[1]
        policy = "tools/test/development.json"
        old_policy = json.loads(z.read("sources/before/" + policy))
        old_policy["scopes"]["bindings"]["targets"].append("rgn.c-api-test-check")
        old_policy["scopes"]["bindings"]["tests"].append("c-api-test-check")
        assert old_policy == json.loads(z.read("sources/after/" + policy))
        old_errors, new_errors = errors(z, "runs/before-review/"), errors(z, "runs/corrected-review/")
        assert len(old_errors) == 91 and len(set(old_errors)) == 83
        assert len(new_errors) == 12 and len(set(new_errors)) == 4
        assert all("native/include/rgn/native_api.h" in row[0] for row in new_errors)
        assert all("memset" in row[3] for row in new_errors)
        for row in new_errors:
            assert row in old_errors
        corrected = json.loads(z.read("runs/corrected-review/receipt.json"))
        assert corrected[-1]["source"] == "native/tests/c_api_test_check_tests.c"
        assert corrected[-1]["exit"] == 0
        for entry in q["feedback"].values():
            result = json.loads(z.read(entry["path"]))
            assert result["passed"] and result["tests"] == entry["tests"]
        for system in ("windows", "linux"):
            assert z.read("identity/before-" + system + ".json") == z.read(
                "identity/final-" + system + ".json")
            probes = json.loads(z.read("runs/probes-" + system + "/qualification.json"))
            assert probes["passed"] and probes["nonliteral_rejected"]
            assert len(probes["rows"]) == 4
            for row in probes["rows"]:
                assert row["passed"] and row["exit"] == 1 and row["expression_evaluated_once"]
            assert json.loads(z.read("runs/cxx-probe-" + system + "/qualification.json"))["passed"]
        assert json.loads(z.read("tools.json"))["passed"]
        assert "Ran 17 tests" in z.read("tools.log").decode()
        memory = json.loads(z.read("runs/memory/qualification.json"))
        assert memory["passed"] and len(memory["rows"]) == 3
        for row in memory["rows"]:
            text = z.read("runs/memory/" + row["name"] + ".log").decode()
            assert "0 errors from 0 contexts" in text and "in use at exit: 0 bytes in 0 blocks" in text
        assert json.loads(z.read(q["documentation_feedback"]))["passed"]
        if args.check_source:
            root = folder.parents[3]
            for source in q["sources"]:
                assert (root / source).read_bytes().replace(b"\r\n", b"\n") == z.read("sources/after/" + source)
    print("Five categories verified:79 source diagnostics resolved;four public initializer alerts retained;"
          "literal diagnostic contract/cleanup probes;52 consumer runs;17 tool tests;Memcheck.")


if __name__ == "__main__":
    main()
