"""Verify Ground ownership, fresh configuration and narrowly bounded machine-code differences."""
import argparse
import hashlib
import json
import lzma
from pathlib import Path
import re
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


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
        source, header, guard = q["sources"]
        old = z.read("sources/before/" + source).decode()
        new = z.read("sources/after/" + source).decode()
        start, end = old.index("float getJitterX("), old.index("bool onHull(", old.index("float getJitterX("))
        functions = old[start:end].rstrip()
        expected = (old[:start] + old[end:]).replace(
            "using rgnGroundBuildDetailGeometry::distance2;",
            "using rgnGroundBuildDetailGeometry::distance2;\n"
            "using rgnGroundBuildDetailGeometry::getJitterX;\n"
            "using rgnGroundBuildDetailGeometry::getJitterY;")
        assert expected == new
        assert functions.replace("float getJitter", "inline float getJitter") in z.read(
            "sources/after/" + header).decode()
        assert z.read("sources/before/" + guard).replace(b"=1321", b"=1319") == z.read(
            "sources/after/" + guard)
        assert json.loads(z.read("count.json"))["after_lines"] == 1319
        for system in ("windows", "linux"):
            before = json.loads(z.read("runs/before-" + system + "/qualification.json"))
            assert before["passed"] and before["guard_exit"] != 0
            assert before["cached_reference_tests"] == 4
            result = json.loads(z.read(q["feedback"][system]))
            assert result["passed"] and result["tests"] == 4
            assert all(row["passed"] for row in result["stages"])
            eq = json.loads(z.read("equivalence-" + system + ".json"))
            assert eq["passed"] and eq["ffi_objects_identical"] == 82
            old_object = z.read("objects/" + system + "/before.obj")
            new_object = z.read("objects/" + system + "/after.obj")
            patched = bytearray(new_object)
            assert len(eq["changes"]) == 3
            assertions = lambda text: {m[1]: i + 1 for i, line in enumerate(text.splitlines())
                                      if (m := re.search(r"rgnGroundBuildAssert\((.*)\);", line))}
            old_assertions, new_assertions = assertions(old), assertions(new)
            line_map = {old_assertions[k]: new_assertions[k] for k in old_assertions}
            for change in eq["changes"]:
                assert line_map[change["old_line"]] == change["new_line"]
                offset = change["file_offset"]
                assert patched[offset:offset + 4] == change["new_line"].to_bytes(4, "little")
                patched[offset:offset + 4] = change["old_line"].to_bytes(4, "little")
            assert bytes(patched) == old_object
            old_archive = lzma.decompress(z.read("reference-" + system + "-native.a.xz"))
            assert digest(old_archive) == eq["reference_archive_sha256"]
            assert old_archive.count(old_object) == 1
            rebuilt = old_archive.replace(old_object, new_object, 1)
            assert digest(rebuilt) == eq["archive_sha256"]
            assert len(rebuilt) == eq["archive_bytes"]
            probe = json.loads(z.read("runs/probe-" + system + "/qualification.json"))
            assert probe["passed"] and probe["comparisons"] == 131094
        for role in ("before", "after"):
            review = json.loads(z.read("runs/" + role + "-review/receipt.json"))
            assert len(review) == 2 and all(row["exit"] == 0 for row in review)
        assert json.loads(z.read("header-review.json"))["passed"]
        assert json.loads(z.read(q["quality_feedback"]))["passed"]
        assert json.loads(z.read(q["documentation_feedback"]))["passed"]
        if args.check_source:
            root = folder.parents[3]
            for path in q["sources"]:
                assert (root / path).read_bytes().replace(b"\r\n", b"\n") == z.read("sources/after/" + path)
    print("Five categories verified:source ratchet restored without widening;"
          "131094 bit comparisons per OS;exact archive reconstruction with only3assertion line updates;"
          "Ground contracts and strict reviews pass.")


if __name__ == "__main__":
    main()
